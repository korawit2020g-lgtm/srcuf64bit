/* PREPARED ONLY: select the Agent/User database. NOT executed by Codex.
   SQL Server 2008; one guarded transactional batch; no GO or ALTER/overwrite.
   user_verify is unchanged. Unfinished rows NEVER expire or auto-resume.
   State4 requires the server's fenced committed GameDB final-save receipt.
   A failed/ambiguous finish leaves the journal blocking login for MANUAL
   reconciliation. Review the actual user_logout body before enabling this.
   Also supports the reviewed char(25) + six int INPUT + @nReturn int OUTPUT
   signature: its unused @extra receives 0; @nReturn is NOT a success proof. */
SET NOCOUNT ON; SET XACT_ABORT ON;
SET ANSI_NULLS ON; SET QUOTED_IDENTIFIER ON; SET ANSI_PADDING ON;
SET ANSI_WARNINGS ON; SET CONCAT_NULL_YIELDS_NULL ON; SET ARITHABORT ON;
SET NUMERIC_ROUNDABORT OFF;
IF @@TRANCOUNT<>0 BEGIN RAISERROR('Run migration outside an existing transaction.',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF DB_NAME() IN(N'master',N'model',N'msdb',N'tempdb')
BEGIN RAISERROR('Select the Agent account database.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.UserInfo',N'U') IS NULL OR OBJECT_ID(N'dbo.user_logout',N'P') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserNum') IS NULL OR COL_LENGTH(N'dbo.UserInfo',N'UserID') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserLoginState') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserAvailable') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'SGNum') IS NULL OR COL_LENGTH(N'dbo.UserInfo',N'SvrNum') IS NULL
BEGIN RAISERROR('Required UserDB account/logout schema is unavailable.',16,1); RETURN; END;
IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInfo') AND name=N'UserNum' AND system_type_id=56)
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInfo') AND name=N'UserID' AND system_type_id IN(167,175))
 OR EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInfo')
   AND name IN(N'UserLoginState',N'UserAvailable',N'SGNum',N'SvrNum') AND system_type_id NOT IN(48,52,56,104))
BEGIN RAISERROR('Unsupported account identity types.',16,1); RETURN; END;
DECLARE @LogoutParameters int,@LogoutOutputs int;
SELECT @LogoutParameters=COUNT(*),@LogoutOutputs=SUM(CONVERT(int,is_output))
 FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.user_logout',N'P');
IF @LogoutParameters NOT IN(6,8)
 OR EXISTS(SELECT 1 FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.user_logout') AND
   ((parameter_id=1 AND (system_type_id NOT IN(167,175) OR max_length<1))
     OR (parameter_id>1 AND (system_type_id<>56 OR max_length<>4))))
 OR NOT (@LogoutOutputs=0 OR (@LogoutParameters=8 AND @LogoutOutputs=1 AND
   NOT EXISTS(SELECT 1 FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.user_logout') AND
     (is_output<>CASE WHEN parameter_id=8 THEN 1 ELSE 0 END
      OR name<>CASE parameter_id WHEN 1 THEN N'@userId' WHEN 2 THEN N'@usernum'
        WHEN 3 THEN N'@gametime' WHEN 4 THEN N'@chanum' WHEN 5 THEN N'@svrgrp'
        WHEN 6 THEN N'@svrnum' WHEN 7 THEN N'@extra' WHEN 8 THEN N'@nReturn' END
      OR (parameter_id=1 AND (system_type_id<>175 OR max_length<>25))))))
BEGIN RAISERROR('user_logout requires 6/8 INPUT parameters or the reviewed 7 INPUT + @nReturn OUTPUT signature.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.OfflinePlayerSessions') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatus') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatusByLogin') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatusToken') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_BeginOfflineSession') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_AdvanceOfflineSession') IS NOT NULL
 OR OBJECT_ID(N'dbo.sp_FinishOfflineSession') IS NOT NULL
BEGIN SELECT N'EXISTS_REVIEW_NO_CHANGES' AS MigrationResult; RETURN; END;
BEGIN TRY
 BEGIN TRANSACTION;
 CREATE TABLE dbo.OfflinePlayerSessions(
  OwnerToken uniqueidentifier NOT NULL CONSTRAINT PK_OfflinePlayerSessions PRIMARY KEY,
  UserNum int NOT NULL, ChaNum int NOT NULL, UserID varchar(25) NOT NULL,
  Mode int NOT NULL, MapID int NOT NULL, SGNum int NOT NULL, SvrNum int NOT NULL,
  State int NOT NULL, CreatedAt datetime NOT NULL DEFAULT(GETDATE()),
  UpdatedAt datetime NOT NULL DEFAULT(GETDATE()),
  CONSTRAINT CK_OfflinePlayerSessions_Identity CHECK(UserNum>0 AND ChaNum>0),
  CONSTRAINT CK_OfflinePlayerSessions_State CHECK(State BETWEEN 0 AND 4),
  CONSTRAINT CK_OfflinePlayerSessions_Mode CHECK(Mode IN(1,2)),
  CONSTRAINT CK_OfflinePlayerSessions_Location CHECK(MapID>=0 AND SGNum>=0 AND SvrNum>=0)
 );
 CREATE UNIQUE INDEX UX_OfflinePlayerSessions_UnfinishedUser
  ON dbo.OfflinePlayerSessions(UserNum) WHERE State>0;
 EXEC(N'CREATE PROCEDURE dbo.sp_OfflineSessionStatus
  @UserNum int,@OwnerToken uniqueidentifier OUTPUT,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET @Result=-1;
  SET @OwnerToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'');
  IF ISNULL(@UserNum,0)<=0 RETURN;
  DECLARE @Rows int,@State int,@Token uniqueidentifier;
  SET @Rows=0;
  SELECT @Rows=COUNT(*) OVER(),@State=State,@Token=OwnerToken
   FROM dbo.OfflinePlayerSessions WHERE UserNum=@UserNum AND State<>0;
  IF @Rows=0 BEGIN SET @Result=0; RETURN; END;
  IF @Rows<>1 OR @State NOT BETWEEN 1 AND 4 OR @Token IS NULL
    OR @Token=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  SET @OwnerToken=@Token; SET @Result=@State;
 END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_OfflineSessionStatusToken
  @UserNum int,@OwnerToken uniqueidentifier,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET @Result=-1;
  IF @UserNum IS NULL OR @UserNum<=0 OR @OwnerToken IS NULL
    OR @OwnerToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  DECLARE @Rows int,@State int; SET @Rows=0;
  SELECT @Rows=COUNT(*) OVER(),@State=State FROM dbo.OfflinePlayerSessions
   WHERE UserNum=@UserNum AND OwnerToken=@OwnerToken;
  IF @Rows<>1 OR @State NOT BETWEEN 0 AND 4 RETURN;
  SET @Result=@State;
 END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_OfflineSessionStatusByLogin
  @Login char(25),@UserNum int OUTPUT,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET @UserNum=0; SET @Result=-1;
  IF @Login IS NULL OR LEN(@Login)=0 RETURN;
  DECLARE @Rows int,@Account int,@State int; SET @Rows=0;
  SELECT @Rows=COUNT(*) OVER(),@Account=U.UserNum,@State=S.State
   FROM dbo.UserInfo AS U INNER JOIN dbo.OfflinePlayerSessions AS S ON S.UserNum=U.UserNum
   WHERE U.UserID=@Login AND S.State<>0;
  IF @Rows=0 BEGIN SET @Result=0; RETURN; END;
  IF @Rows<>1 OR ISNULL(@Account,0)<=0 OR @State NOT BETWEEN 1 AND 4 RETURN;
  SET @UserNum=@Account; SET @Result=@State;
 END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_BeginOfflineSession
  @UserNum int,@ChaNum int,@OwnerToken uniqueidentifier,@Mode int,@MapID int,
  @SGNum int,@SvrNum int,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  SET IMPLICIT_TRANSACTIONS OFF;
  SET ANSI_WARNINGS ON; SET ANSI_PADDING ON; SET CONCAT_NULL_YIELDS_NULL ON;
  SET ARITHABORT ON; SET NUMERIC_ROUNDABORT OFF;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0)<=0 OR ISNULL(@ChaNum,0)<=0 OR ISNULL(@Mode,0) NOT IN(1,2)
    OR ISNULL(@MapID,-1)<0 OR ISNULL(@SGNum,-1)<0 OR ISNULL(@SvrNum,-1)<0 OR @OwnerToken IS NULL
    OR @OwnerToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Rows int,@Name varchar(25),@NameBytes int,@Login int,@Available int,@Group int,@Server int;
   SET @Rows=0;
   SELECT @Rows=COUNT(*) OVER(),@Name=RTRIM(UserID),@NameBytes=DATALENGTH(RTRIM(UserID)),
     @Login=UserLoginState,@Available=UserAvailable,@Group=SGNum,@Server=SvrNum
    FROM dbo.UserInfo WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
   IF @Rows<>1 OR ISNULL(@NameBytes,0) NOT BETWEEN 1 AND 25 OR ISNULL(@Login,-1)<>1 OR ISNULL(@Available,-1)<>1
      OR ISNULL(@Group,-1)<>@SGNum OR ISNULL(@Server,-1)<>@SvrNum OR @Name IS NULL
   BEGIN ROLLBACK; SET @Result=0; RETURN; END;
   IF EXISTS(SELECT 1 FROM dbo.OfflinePlayerSessions WITH(UPDLOCK,HOLDLOCK) WHERE OwnerToken=@OwnerToken)
   BEGIN
    IF EXISTS(SELECT 1 FROM dbo.OfflinePlayerSessions WHERE OwnerToken=@OwnerToken
      AND UserNum=@UserNum AND ChaNum=@ChaNum AND UserID=@Name AND Mode=@Mode AND MapID=@MapID
      AND SGNum=@SGNum AND SvrNum=@SvrNum AND State BETWEEN 1 AND 4) SET @Result=1;
    ELSE SET @Result=0;
    COMMIT; RETURN;
   END;
   IF EXISTS(SELECT 1 FROM dbo.OfflinePlayerSessions WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum AND State<>0)
   BEGIN ROLLBACK; SET @Result=0; RETURN; END;
   INSERT dbo.OfflinePlayerSessions(OwnerToken,UserNum,ChaNum,UserID,Mode,MapID,SGNum,SvrNum,State)
    VALUES(@OwnerToken,@UserNum,@ChaNum,@Name,@Mode,@MapID,@SGNum,@SvrNum,1);
   COMMIT; SET @Result=1;
  END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; SET @Result=-1; END CATCH;
 END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_AdvanceOfflineSession
  @UserNum int,@OwnerToken uniqueidentifier,@Stage int,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  SET IMPLICIT_TRANSACTIONS OFF;
  SET ANSI_WARNINGS ON; SET ANSI_PADDING ON; SET CONCAT_NULL_YIELDS_NULL ON;
  SET ARITHABORT ON; SET NUMERIC_ROUNDABORT OFF;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0)<=0 OR ISNULL(@Stage,0) NOT BETWEEN 1 AND 4 OR @OwnerToken IS NULL
    OR @OwnerToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Account int,@Current int,@Rows int; SET @Current=-1; SET @Rows=0;
   SELECT @Rows=COUNT(*) OVER(),@Account=UserNum FROM dbo.UserInfo WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
   IF @Rows<>1 OR @Account IS NULL BEGIN ROLLBACK; RETURN; END;
   SELECT @Current=State FROM dbo.OfflinePlayerSessions WITH(UPDLOCK,HOLDLOCK)
    WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum;
   IF @Current=@Stage BEGIN COMMIT; SET @Result=1; RETURN; END;
   IF NOT ((@Current=1 AND @Stage IN(2,3)) OR (@Current=2 AND @Stage=3) OR (@Current=3 AND @Stage=4))
   BEGIN ROLLBACK; SET @Result=0; RETURN; END;
   UPDATE dbo.OfflinePlayerSessions SET State=@Stage,UpdatedAt=GETDATE()
    WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum AND State=@Current;
   IF @@ROWCOUNT<>1 BEGIN ROLLBACK; RETURN; END;
   COMMIT; SET @Result=1;
  END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; SET @Result=-1; END CATCH;
 END;');
 EXEC(N'CREATE PROCEDURE dbo.sp_FinishOfflineSession
  @UserNum int,@OwnerToken uniqueidentifier,@GameTime int,@TotalTime int,@OfflineTime int,@Result int OUTPUT
 AS BEGIN
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  SET IMPLICIT_TRANSACTIONS OFF;
  SET ANSI_WARNINGS ON; SET ANSI_PADDING ON; SET CONCAT_NULL_YIELDS_NULL ON;
  SET ARITHABORT ON; SET NUMERIC_ROUNDABORT OFF;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0)<=0 OR ISNULL(@GameTime,-1)<0 OR ISNULL(@TotalTime,-1)<0 OR ISNULL(@OfflineTime,-1)<0 OR @OwnerToken IS NULL
    OR @OwnerToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  /* Released history is immutable: replay never calls user_logout again. */
  IF EXISTS(SELECT 1 FROM dbo.OfflinePlayerSessions WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum AND State=0)
  BEGIN SET @Result=1; RETURN; END;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Rows int,@Name varchar(25),@NameBytes int,@Login int,@Group int,@Server int,
           @ClaimName varchar(25),@Char int,@ClaimGroup int,@ClaimServer int,@State int,
           @Parameters int,@OutputParameters int,@LegacyReturn int,@IdWidth int,@ExpectedTransactionDepth int;
   SET @Rows=0; SET @State=-1;
   SELECT @Rows=COUNT(*) OVER(),@Name=RTRIM(UserID),@NameBytes=DATALENGTH(RTRIM(UserID)),
      @Login=UserLoginState,@Group=SGNum,@Server=SvrNum
    FROM dbo.UserInfo WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
   SELECT @State=State,@ClaimName=UserID,@Char=ChaNum,@ClaimGroup=SGNum,@ClaimServer=SvrNum
    FROM dbo.OfflinePlayerSessions WITH(UPDLOCK,HOLDLOCK) WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum;
   IF @State=0 BEGIN COMMIT; SET @Result=1; RETURN; END;
   IF @State<>4 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
   IF @Rows<>1 OR @Name IS NULL OR ISNULL(@NameBytes,0) NOT BETWEEN 1 AND 25 OR ISNULL(@Login,-1)<>1
      OR @Name<>@ClaimName OR ISNULL(@Group,-1)<>@ClaimGroup OR ISNULL(@Server,-1)<>@ClaimServer
   BEGIN ROLLBACK; RETURN; END;
   SELECT @Parameters=COUNT(*),@OutputParameters=SUM(CONVERT(int,is_output))
    FROM sys.parameters WHERE object_id=OBJECT_ID(N''dbo.user_logout'',N''P'');
   SELECT @IdWidth=max_length FROM sys.parameters WHERE object_id=OBJECT_ID(N''dbo.user_logout'',N''P'') AND parameter_id=1;
   IF @Parameters NOT IN(6,8) OR @IdWidth<@NameBytes
      OR EXISTS(SELECT 1 FROM sys.parameters WHERE object_id=OBJECT_ID(N''dbo.user_logout'',N''P'') AND
       ((parameter_id=1 AND (system_type_id NOT IN(167,175) OR max_length<1))
        OR (parameter_id>1 AND (system_type_id<>56 OR max_length<>4))))
      OR NOT (@OutputParameters=0 OR (@Parameters=8 AND @OutputParameters=1 AND
       NOT EXISTS(SELECT 1 FROM sys.parameters WHERE object_id=OBJECT_ID(N''dbo.user_logout'') AND
        (is_output<>CASE WHEN parameter_id=8 THEN 1 ELSE 0 END
         OR name<>CASE parameter_id WHEN 1 THEN N''@userId'' WHEN 2 THEN N''@usernum''
           WHEN 3 THEN N''@gametime'' WHEN 4 THEN N''@chanum'' WHEN 5 THEN N''@svrgrp''
           WHEN 6 THEN N''@svrnum'' WHEN 7 THEN N''@extra'' WHEN 8 THEN N''@nReturn'' END
         OR (parameter_id=1 AND (system_type_id<>175 OR max_length<>25))))))
   BEGIN ROLLBACK; RETURN; END;
   SET @ExpectedTransactionDepth=@@TRANCOUNT;
   IF @Parameters=6 EXEC dbo.user_logout @Name,@UserNum,@GameTime,@Char,@ClaimGroup,@ClaimServer;
   ELSE IF @OutputParameters=1
   BEGIN
    /* Reviewed @extra is unused; the legacy body does not assign @nReturn.
       Never pass accumulated time as @extra or trust the unset output. */
    SET @LegacyReturn=NULL;
    EXEC dbo.user_logout @Name,@UserNum,@GameTime,@Char,@ClaimGroup,@ClaimServer,0,@LegacyReturn OUTPUT;
   END
   ELSE EXEC dbo.user_logout @Name,@UserNum,@GameTime,@Char,@ClaimGroup,@ClaimServer,@TotalTime,@OfflineTime;
   SET NOCOUNT ON;
   /* No ledger release write occurred before the legacy procedure. If it
      commits/rolls back unexpectedly, retain durable State4 and fail closed. */
   IF @@TRANCOUNT<>@ExpectedTransactionDepth OR XACT_STATE()<>1
   BEGIN IF @@TRANCOUNT>0 ROLLBACK; RETURN; END;
   IF (SELECT COUNT(*) FROM dbo.UserInfo WHERE UserNum=@UserNum)<>1
      OR NOT EXISTS(SELECT 1 FROM dbo.UserInfo WHERE UserNum=@UserNum AND UserID=@ClaimName AND UserLoginState=0)
   BEGIN ROLLBACK; RETURN; END;
   UPDATE dbo.OfflinePlayerSessions SET State=0,UpdatedAt=GETDATE()
    WHERE OwnerToken=@OwnerToken AND UserNum=@UserNum AND State=4;
   IF @@ROWCOUNT<>1 BEGIN ROLLBACK; RETURN; END;
   COMMIT; SET @Result=1;
  END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; SET @Result=-1; END CATCH;
 END;');
 COMMIT TRANSACTION;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @MigrationError nvarchar(2048); SET @MigrationError=ERROR_MESSAGE();
 RAISERROR('%s',16,1,@MigrationError); RETURN;
END CATCH;
SELECT N'CREATED_P2_ACCOUNT_JOURNAL_USER_VERIFY_UNCHANGED_REVIEW_BEFORE_ENABLE' AS MigrationResult;
