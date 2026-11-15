/* PREPARED ONLY. Run in the USER database, despite older Bot SQL comments.
   Existing dbo.BotAccountTime and sp_BotAccountTime are NOT replaced.
   Receipt GUIDs are permanent operation IDs; never recycle or delete them.
   No live SQL was executed by Codex. SQL Server 2008, no GO/overwrite. */
SET NOCOUNT ON; SET XACT_ABORT ON;
IF @@TRANCOUNT<>0 BEGIN RAISERROR('Run migration outside an existing transaction.',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF DB_NAME() IN(N'master',N'model',N'msdb',N'tempdb')
BEGIN RAISERROR('Select the Agent/User account database.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.BotAccountTime',N'U') IS NULL
 OR COL_LENGTH(N'dbo.BotAccountTime',N'UserNum') IS NULL
 OR COL_LENGTH(N'dbo.BotAccountTime',N'DayKey') IS NULL
 OR COL_LENGTH(N'dbo.BotAccountTime',N'FreeUsedSeconds') IS NULL
 OR COL_LENGTH(N'dbo.BotAccountTime',N'PaidSeconds') IS NULL
 OR COL_LENGTH(N'dbo.BotAccountTime',N'UpdatedAt') IS NULL
 OR EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.BotAccountTime')
   AND name IN(N'UserNum',N'DayKey',N'FreeUsedSeconds',N'PaidSeconds') AND (system_type_id<>56 OR is_nullable<>0))
BEGIN RAISERROR('Existing canonical UserDB BotAccountTime schema is required.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.OfflineBotDebitReceipt') IS NOT NULL OR OBJECT_ID(N'dbo.sp_OfflineBotDebit') IS NOT NULL
BEGIN SELECT N'EXISTS_REVIEW_NO_CHANGES' AS MigrationResult; RETURN; END;
BEGIN TRY
 BEGIN TRANSACTION;
 CREATE TABLE dbo.OfflineBotDebitReceipt(
  Receipt uniqueidentifier NOT NULL CONSTRAINT PK_OfflineBotDebitReceipt PRIMARY KEY,
  UserNum int NOT NULL, Seconds int NOT NULL, FreeLimit int NOT NULL,
  Remaining int NOT NULL, DayKey int NOT NULL, CreatedAt datetime NOT NULL DEFAULT(GETDATE()),
  CONSTRAINT CK_OfflineBotDebitReceipt_Inputs CHECK(UserNum>0 AND Seconds>=0 AND FreeLimit>0),
  CONSTRAINT CK_OfflineBotDebitReceipt_Result CHECK(Remaining>=0 OR Remaining=-2)
 );
 EXEC(N'CREATE PROCEDURE dbo.sp_OfflineBotDebit
  @UserNum int,@Seconds int,@FreeLimit int,@Receipt uniqueidentifier,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  SET IMPLICIT_TRANSACTIONS OFF;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0)<=0 OR ISNULL(@Seconds,-1)<0 OR ISNULL(@FreeLimit,0)<=0 OR @Receipt IS NULL
    OR @Receipt=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @PriorUser int,@PriorSeconds int,@PriorLimit int,@PriorRemaining int;
   SELECT @PriorUser=UserNum,@PriorSeconds=Seconds,@PriorLimit=FreeLimit,@PriorRemaining=Remaining
    FROM dbo.OfflineBotDebitReceipt WITH(UPDLOCK,HOLDLOCK) WHERE Receipt=@Receipt;
   IF @PriorUser IS NOT NULL
   BEGIN
    IF @PriorUser=@UserNum AND @PriorSeconds=@Seconds AND @PriorLimit=@FreeLimit SET @Result=@PriorRemaining;
    COMMIT; RETURN;
   END;
   DECLARE @Rows int,@StoredDay int,@FreeUsed int,@Paid int,@DayKey int,@FreeRemaining int,@UseFree int,@Balance bigint;
   SET @Rows=0;
   SELECT @Rows=COUNT(*) OVER(),@StoredDay=DayKey,@FreeUsed=FreeUsedSeconds,@Paid=PaidSeconds
    FROM dbo.BotAccountTime WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
   /* Sample midnight AFTER locks. Paid carries; only the daily free usage resets. */
   SET @DayKey=CONVERT(int,CONVERT(char(8),GETDATE(),112));
   IF @Rows>1 BEGIN ROLLBACK; RETURN; END;
   IF @Rows=0
   BEGIN
    INSERT dbo.BotAccountTime(UserNum,DayKey,FreeUsedSeconds,PaidSeconds) VALUES(@UserNum,@DayKey,0,0);
    SET @StoredDay=@DayKey; SET @FreeUsed=0; SET @Paid=0;
   END;
   IF @StoredDay IS NULL OR @FreeUsed IS NULL OR @Paid IS NULL OR @FreeUsed<0 OR @Paid<0
   BEGIN ROLLBACK; RETURN; END;
   IF @StoredDay<>@DayKey
   BEGIN
    SET @FreeUsed=0;
    UPDATE dbo.BotAccountTime SET DayKey=@DayKey,FreeUsedSeconds=0,UpdatedAt=GETDATE() WHERE UserNum=@UserNum;
   END;
   SET @FreeRemaining=CASE WHEN @FreeUsed>=@FreeLimit THEN 0 ELSE @FreeLimit-@FreeUsed END;
   SET @Balance=CONVERT(bigint,@FreeRemaining)+CONVERT(bigint,@Paid);
   IF @Balance<@Seconds SET @Result=-2;
   ELSE
   BEGIN
    IF @Balance-@Seconds>2147483647 BEGIN ROLLBACK; RETURN; END;
    SET @UseFree=CASE WHEN @FreeRemaining<@Seconds THEN @FreeRemaining ELSE @Seconds END;
    UPDATE dbo.BotAccountTime SET FreeUsedSeconds=@FreeUsed+@UseFree,
      PaidSeconds=@Paid-(@Seconds-@UseFree),UpdatedAt=GETDATE() WHERE UserNum=@UserNum;
    IF @@ROWCOUNT<>1 BEGIN ROLLBACK; RETURN; END;
    SET @Result=CONVERT(int,@Balance-@Seconds);
   END;
   /* Cache insufficient receipts too: retry cannot acquire a new meaning after
      midnight or a top-up. A new real operation needs a new receipt GUID. */
   INSERT dbo.OfflineBotDebitReceipt(Receipt,UserNum,Seconds,FreeLimit,Remaining,DayKey)
    VALUES(@Receipt,@UserNum,@Seconds,@FreeLimit,@Result,@DayKey);
   COMMIT;
  END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; SET @Result=-1; END CATCH;
 END;');
 COMMIT TRANSACTION;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @MigrationError nvarchar(2048); SET @MigrationError=ERROR_MESSAGE();
 RAISERROR('%s',16,1,@MigrationError); RETURN;
END CATCH;
SELECT N'CREATED_P2_IDEMPOTENT_USERDB_BOT_DEBIT_REVIEW_BEFORE_ENABLE' AS MigrationResult;
