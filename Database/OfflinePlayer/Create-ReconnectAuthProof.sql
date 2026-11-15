/* PREPARED MIGRATION, NOT EXECUTED BY CODEX.
   Select the Agent account database containing the supplied dbo.user_verify.
   This creates a NEW read-only authentication proof procedure. It does NOT
   replace user_verify, log in/out an account, clear a lock, or change passwords.
   Review and back up first. SQL Server 2008 compatible; one guarded batch.
   An existing procedure is deliberately NOT overwritten.
   Match future changes to user_verify's authentication policy here as well. */
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF DB_NAME() IN(N'master',N'model',N'msdb',N'tempdb')
BEGIN
    RAISERROR('Select the Agent account database, not a system database.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.user_verify',N'P') IS NULL
   OR OBJECT_ID(N'dbo.UserInfo',N'U') IS NULL
   OR OBJECT_ID(N'dbo.BlockAddress',N'U') IS NULL
   OR OBJECT_ID(N'dbo.IPInfo',N'U') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserNum') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserID') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserPass') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserLoginState') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserAvailable') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserBlock') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserBlockDate') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'SGNum') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'SvrNum') IS NULL
   OR COL_LENGTH(N'dbo.BlockAddress',N'BlockAddress') IS NULL
   OR COL_LENGTH(N'dbo.IPInfo',N'ipAddress') IS NULL
   OR COL_LENGTH(N'dbo.IPInfo',N'useAvailable') IS NULL
BEGIN
    RAISERROR('The supplied account login schema is required. No changes made.',16,1);
    RETURN;
END;
IF NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInfo')
              AND name=N'UserNum' AND system_type_id=56)
   OR EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInfo')
             AND name IN(N'UserBlock',N'UserLoginState',N'UserAvailable',N'SGNum',N'SvrNum')
             AND system_type_id NOT IN(48,52,56,104))
   OR EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.IPInfo')
             AND name=N'useAvailable' AND system_type_id NOT IN(48,52,56,104))
BEGIN
    RAISERROR('Unsupported account identity/flag types. No changes made.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth') IS NOT NULL
BEGIN
    SELECT N'EXISTS_REVIEW_BEFORE_REPLACING' AS MigrationResult,
           OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth')) AS ExistingDefinition;
    RETURN;
END;

BEGIN TRY
EXEC(N'CREATE PROCEDURE dbo.sp_OfflinePlayerReconnectAuth
    @userId char(25), @userPass char(25), @userIp char(25),
    @SvrGrpNum int, @SvrNum int, @proPass varchar(6), @proNum varchar(2),
    @nReturn int OUTPUT
AS
BEGIN
    /* OfflinePlayer reconnect-auth v1. Proof only; no account state writes. */
    SET NOCOUNT ON;
    SET @nReturn=0;
    DECLARE @UserNum int, @Blocked int, @BlockUntil datetime,@AccountRows int;
    SET @UserNum=0;
    SET @AccountRows=0;
    /* COUNT(*) OVER() counts the exact same filtered rows without nullable
       MAX aggregates (whose warnings would make strict ODBC proof fail). */
    SELECT @AccountRows=COUNT(*) OVER(),@UserNum=UserNum,
           @Blocked=UserBlock,@BlockUntil=UserBlockDate
    FROM dbo.UserInfo
    WHERE UserID=@userId AND UserPass=@userPass AND UserAvailable=1
      AND UserLoginState=1 AND SGNum=@SvrGrpNum AND SvrNum=@SvrNum;
    IF @AccountRows<>1 OR ISNULL(@UserNum,0)<=0 RETURN 0;
    IF @Blocked IS NULL OR @Blocked NOT IN(0,1) RETURN 0;
    IF @Blocked=1 AND (@BlockUntil IS NULL OR @BlockUntil>GETDATE()) RETURN 0;

    /* user_verify returns duplicate BEFORE these gates. Recheck them here.
       LastLoginDate delay remains in user_verify on the subsequent login;
       passing time is never a save acknowledgement or permission to enter. */
    IF EXISTS(SELECT 1 FROM dbo.BlockAddress WHERE BlockAddress=@userIp)
    BEGIN
        IF @proNum IS NULL OR LEN(@proNum)<1 OR LEN(@proNum)>2
           OR @proNum LIKE ''%[^0-9]%'' OR @proPass IS NULL RETURN 0;
        DECLARE @Column sysname,@SQL nvarchar(1024),@Matches int;
        SET @Column=N''pwd''+CONVERT(nvarchar(2),@proNum);
        IF COL_LENGTH(N''dbo.Randpass'',@Column) IS NULL RETURN 0;
        SET @Matches=0;
        SET @SQL=N''SELECT @Count=COUNT(*) FROM dbo.Randpass WHERE userid=@ID AND ''
            +QUOTENAME(@Column)+N''=@Proof;'';
        EXEC sys.sp_executesql @SQL,
            N''@ID char(25),@Proof varchar(6),@Count int OUTPUT'',
            @ID=@userId,@Proof=@proPass,@Count=@Matches OUTPUT;
        IF @Matches<>1 RETURN 0;
    END;

    /* A recorded disallowed IP is denied; unknown IP remains allowed as in
       the supplied procedure. Conflicting duplicate IP rows fail closed. */
    IF EXISTS(SELECT 1 FROM dbo.IPInfo WHERE ipAddress=@userIp
              AND ISNULL(useAvailable,0)<>1) RETURN 0;
    SET @nReturn=@UserNum;
    RETURN @nReturn;
END;');
    IF OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth',N'P') IS NULL
       OR (SELECT COUNT(*) FROM sys.parameters
           WHERE object_id=OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth'))<>8
        RAISERROR('Reconnect authentication procedure verification failed.',16,1);
END TRY
BEGIN CATCH
    DECLARE @MigrationError nvarchar(2048);
    SET @MigrationError=ERROR_MESSAGE();
    RAISERROR(@MigrationError,16,1);
    RETURN;
END CATCH;

SELECT N'PASS_RECONNECT_AUTH_PROOF_CREATED_USER_VERIFY_UNCHANGED' AS MigrationResult;
