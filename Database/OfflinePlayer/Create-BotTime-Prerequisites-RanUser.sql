/* PREPARED ONLY: fresh canonical Bot-time prerequisites for this RanUser.
   SQL Server 2008; one transaction; no overwrite; no player rows seeded.
   Reviewed visible databases had no canonical normal/Premium objects.
   Require sysadmin metadata visibility and reject ANY existing object in
   user databases before creating an empty second balance store.
   Procedure bodies reuse SQL/BotAccountTime.sql and SQL/BotPremiumTime.sql
   unchanged except ALTER -> CREATE. Their older GAME comments do not match
   the current Server's m_pUserDB calls. No live SQL executed by Codex. */
USE [RanUser];
SET NOCOUNT ON; SET XACT_ABORT ON;
IF @@TRANCOUNT<>0
BEGIN RAISERROR('Run prerequisite outside an existing transaction.',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF DB_NAME()<>N'RanUser' OR OBJECT_ID(N'dbo.UserInfo',N'U') IS NULL
 OR COL_LENGTH(N'dbo.UserInfo',N'UserNum') IS NULL
BEGIN RAISERROR('Select the actual RanUser account database with UserInfo.',16,1); RETURN; END;
IF ISNULL(IS_SRVROLEMEMBER(N'sysadmin'),0)<>1
BEGIN RAISERROR('Fresh prerequisite requires sysadmin metadata visibility to exclude existing Bot balances.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM sys.databases WHERE database_id>4 AND source_database_id IS NULL
 AND (state<>0 OR ISNULL(HAS_DBACCESS(name),0)<>1))
BEGIN RAISERROR('Cannot exclude legacy Bot balances in unavailable user databases. Review before creating tables.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM sys.databases AS D WHERE D.database_id>4 AND D.source_database_id IS NULL AND
 (OBJECT_ID(QUOTENAME(D.name)+N'.dbo.BotAccountTime') IS NOT NULL
  OR OBJECT_ID(QUOTENAME(D.name)+N'.dbo.sp_BotAccountTime') IS NOT NULL
  OR OBJECT_ID(QUOTENAME(D.name)+N'.dbo.BotPremiumTime') IS NOT NULL
  OR OBJECT_ID(QUOTENAME(D.name)+N'.dbo.sp_BotPremiumTime') IS NOT NULL))
BEGIN
 SELECT N'BLOCKED_BOT_TIME_OBJECTS_ALREADY_PRESENT_REVIEW_REQUIRED' AS MigrationResult;
 RETURN;
END;
BEGIN TRY
 BEGIN TRANSACTION;
 CREATE TABLE dbo.BotAccountTime (
  UserNum int NOT NULL CONSTRAINT PK_BotAccountTime PRIMARY KEY,
  DayKey int NOT NULL,
  FreeUsedSeconds int NOT NULL DEFAULT(0),
  PaidSeconds int NOT NULL DEFAULT(0),
  UpdatedAt datetime NOT NULL DEFAULT(GETDATE()),
  CONSTRAINT CK_BotAccountTime_Free CHECK(FreeUsedSeconds>=0),
  CONSTRAINT CK_BotAccountTime_Paid CHECK(PaidSeconds>=0)
 );
 CREATE TABLE dbo.BotPremiumTime (
  UserNum int NOT NULL CONSTRAINT PK_BotPremiumTime PRIMARY KEY,
  ExpiresAtUTC datetime NOT NULL,
  UpdatedAtUTC datetime NOT NULL DEFAULT(GETUTCDATE())
 );
 EXEC(N'CREATE PROCEDURE dbo.sp_BotAccountTime
 @Mode int,             -- 0=query, 1=consume, 2=add paid seconds
 @UserNum int,
 @Seconds int,
 @FreeLimit int,
 @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @UserNum<=0 OR @Seconds<0 OR @FreeLimit<=0 RETURN;

 DECLARE @DayKey int, @StoredDay int, @FreeUsed int, @Paid int,
         @FreeRemain int, @Need int, @UseFree int;
 SET @DayKey=CONVERT(int,CONVERT(char(8),GETDATE(),112));

 BEGIN TRAN;
 SELECT @StoredDay=DayKey,@FreeUsed=FreeUsedSeconds,@Paid=PaidSeconds
  FROM dbo.BotAccountTime WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;

 IF @StoredDay IS NULL
 BEGIN
  INSERT dbo.BotAccountTime(UserNum,DayKey,FreeUsedSeconds,PaidSeconds)
   VALUES(@UserNum,@DayKey,0,0);
  SET @StoredDay=@DayKey; SET @FreeUsed=0; SET @Paid=0;
 END;

 IF @StoredDay<>@DayKey
 BEGIN
  SET @StoredDay=@DayKey; SET @FreeUsed=0;
  UPDATE dbo.BotAccountTime SET DayKey=@DayKey,FreeUsedSeconds=0,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END;

 IF @Mode=2
 BEGIN
  IF @Seconds<=0 OR @Paid>2147483646-@Seconds-@FreeLimit
  BEGIN ROLLBACK; RETURN; END;
  SET @Paid=@Paid+@Seconds;
  UPDATE dbo.BotAccountTime SET PaidSeconds=@Paid,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END
 ELSE IF @Mode=1
 BEGIN
  SET @FreeRemain=@FreeLimit-@FreeUsed;
  IF @FreeRemain<0 SET @FreeRemain=0;
  IF CONVERT(bigint,@FreeRemain)+CONVERT(bigint,@Paid)<@Seconds
  BEGIN SET @Result=-2; COMMIT; RETURN; END;

  SET @Need=@Seconds;
  SET @UseFree=CASE WHEN @FreeRemain<@Need THEN @FreeRemain ELSE @Need END;
  SET @FreeUsed=@FreeUsed+@UseFree;
  SET @Paid=@Paid-(@Need-@UseFree);
  UPDATE dbo.BotAccountTime
   SET FreeUsedSeconds=@FreeUsed,PaidSeconds=@Paid,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END
 ELSE IF @Mode<>0
 BEGIN ROLLBACK; RETURN; END;

 SET @FreeRemain=@FreeLimit-@FreeUsed;
 IF @FreeRemain<0 SET @FreeRemain=0;
 -- Encode remaining+1 so an ODBC failure returning zero can never grant time.
 SET @Result=@FreeRemain+@Paid+1;
 COMMIT;
END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_BotPremiumTime
 @Mode int, -- 0=query, 1=extend by seconds; encoded result is remaining+1
 @UserNum int,
 @Seconds int,
 @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @UserNum<=0 OR @Seconds<0 OR @Mode NOT IN (0,1) RETURN;
 IF @Mode=1 AND (@Seconds<=0 OR @Seconds>31536000) RETURN;
 DECLARE @Now datetime, @Expiry datetime, @Base datetime, @Remaining int;
 BEGIN TRAN;
 SELECT @Expiry=ExpiresAtUTC FROM dbo.BotPremiumTime WITH(UPDLOCK,HOLDLOCK)
  WHERE UserNum=@UserNum;
 SET @Now=GETUTCDATE(); -- Sample after taking the lock, not before a possible DB wait.
 IF @Mode=1
 BEGIN
  SET @Base=CASE WHEN @Expiry IS NULL OR @Expiry<@Now THEN @Now ELSE @Expiry END;
  IF DATEDIFF(second,@Now,@Base)>31536000-@Seconds
  BEGIN ROLLBACK; RETURN; END;
  IF @Expiry IS NULL
   INSERT dbo.BotPremiumTime(UserNum,ExpiresAtUTC,UpdatedAtUTC)
    VALUES(@UserNum,DATEADD(second,@Seconds,@Base),@Now);
  ELSE
   UPDATE dbo.BotPremiumTime SET ExpiresAtUTC=DATEADD(second,@Seconds,@Base),
    UpdatedAtUTC=@Now WHERE UserNum=@UserNum;
  SET @Expiry=DATEADD(second,@Seconds,@Base);
 END;
 SET @Remaining=CASE WHEN @Expiry IS NULL OR @Expiry<=@Now THEN 0
  ELSE DATEDIFF(second,@Now,@Expiry) END;
 SET @Result=@Remaining+1; -- ODBC failure (zero) cannot grant a license.
 COMMIT;
END;');

 COMMIT TRANSACTION;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @MigrationError nvarchar(2048); SET @MigrationError=ERROR_MESSAGE();
 RAISERROR('%s',16,1,@MigrationError); RETURN;
END CATCH;
SELECT N'CREATED_EMPTY_CANONICAL_BOT_TIME_PREREQUISITES_RUN_03_NEXT' AS MigrationResult;
