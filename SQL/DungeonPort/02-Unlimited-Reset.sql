USE [RanUser];
SET NOCOUNT ON;
SET XACT_ABORT ON;
/* Unlimited reset cards are the default. Finite mode remains available with
   @ResetUnlimited=0. ResetCount is a BIGINT receipt epoch, never a wrapping byte.
   The quota day remains 00:00 Thailand (GETUTCDATE()+7), captured once per SP.
   This file is ONE batch: RETURN in a preflight stops all later changes.
   Do not split it into separate selections/batches when running in SSMS. */

IF OBJECT_ID(N'dbo.MonsterHuntDailyAccount',N'U') IS NULL
   OR OBJECT_ID(N'dbo.AbyssInvasionDailyAccount',N'U') IS NULL
BEGIN
    PRINT N'UNLIMITED_RESET_PATCH_REQUIRES_BOTH_DAILY_TABLES_RUN_FULL_INSTALLERS_FIRST';
    RETURN;
END;
IF OBJECT_ID(N'dbo.usp_MonsterHuntGetDaily',N'P') IS NULL
   OR OBJECT_ID(N'dbo.usp_MonsterHuntResetDaily',N'P') IS NULL
   OR OBJECT_ID(N'dbo.usp_AbyssInvasionGetDaily',N'P') IS NULL
   OR OBJECT_ID(N'dbo.usp_AbyssInvasionResetDaily',N'P') IS NULL
BEGIN
    PRINT N'UNLIMITED_RESET_PATCH_REQUIRES_FOUR_DAILY_PROCEDURES_RUN_FULL_INSTALLERS_FIRST';
    RETURN;
END;
IF OBJECT_ID(N'dbo.MonsterHuntDailyAccount',N'U') IS NOT NULL
BEGIN
    IF NOT EXISTS
    (SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount')
     AND name=N'ResetCount' AND system_type_id IN (48,52,56,127)
     AND user_type_id=system_type_id AND is_nullable=0)
    BEGIN PRINT N'REVIEW_MonsterHuntDailyAccount_ResetCount_MUST_BE_NOT_NULL_STANDARD_INTEGER'; RETURN; END;
    -- A custom check is not silently dropped. Only this feature's owned
    -- nonnegative/old 0..255 ResetCount check may be replaced.
    IF EXISTS
    (SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount')
     AND definition COLLATE Latin1_General_CI_AS LIKE N'%ResetCount%'
     AND name<>N'CK_MHDA_ResetCount')
    BEGIN PRINT N'REVIEW_MonsterHuntDailyAccount_CUSTOM_RESETCOUNT_CHECK_NOT_CHANGED'; RETURN; END;
    DECLARE @PF_MHDA_Definition NVARCHAR(MAX);
    SELECT @PF_MHDA_Definition=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount') AND name=N'CK_MHDA_ResetCount';
    SET @PF_MHDA_Definition=LOWER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(@PF_MHDA_Definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),CHAR(9),N''),CHAR(10),N''),CHAR(13),N''));
    IF @PF_MHDA_Definition IS NOT NULL AND @PF_MHDA_Definition NOT IN
       (N'resetcount>=0',N'resetcount>=0andresetcount<=255',
        N'resetcount<=255andresetcount>=0',N'resetcountbetween0and255')
    BEGIN PRINT N'REVIEW_MonsterHuntDailyAccount_OWNED_RESETCOUNT_CHECK_DEFINITION_NOT_RECOGNIZED'; RETURN; END;
    IF EXISTS
    (SELECT 1 FROM sys.columns C WHERE C.object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount')
     AND C.name=N'ResetCount' AND C.default_object_id<>0
     AND NOT EXISTS(SELECT 1 FROM sys.default_constraints D WHERE D.object_id=C.default_object_id))
    BEGIN PRINT N'REVIEW_MonsterHuntDailyAccount_LEGACY_BOUND_DEFAULT_NOT_CHANGED'; RETURN; END;
END;
IF OBJECT_ID(N'dbo.MonsterHuntEntryReceipt',N'U') IS NOT NULL
BEGIN
    IF NOT EXISTS
    (SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt')
     AND name=N'ResetCount' AND system_type_id IN (48,52,56,127)
     AND user_type_id=system_type_id AND is_nullable=0)
    BEGIN PRINT N'REVIEW_MonsterHuntEntryReceipt_ResetCount_MUST_BE_NOT_NULL_STANDARD_INTEGER'; RETURN; END;
    -- A custom check is not silently dropped. Only this feature's owned
    -- nonnegative/old 0..255 ResetCount check may be replaced.
    IF EXISTS
    (SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt')
     AND definition COLLATE Latin1_General_CI_AS LIKE N'%ResetCount%'
     AND name<>N'CK_MHDR_ResetCount')
    BEGIN PRINT N'REVIEW_MonsterHuntEntryReceipt_CUSTOM_RESETCOUNT_CHECK_NOT_CHANGED'; RETURN; END;
    DECLARE @PF_MHDR_Definition NVARCHAR(MAX);
    SELECT @PF_MHDR_Definition=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt') AND name=N'CK_MHDR_ResetCount';
    SET @PF_MHDR_Definition=LOWER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(@PF_MHDR_Definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),CHAR(9),N''),CHAR(10),N''),CHAR(13),N''));
    IF @PF_MHDR_Definition IS NOT NULL AND @PF_MHDR_Definition NOT IN
       (N'resetcount>=0',N'resetcount>=0andresetcount<=255',
        N'resetcount<=255andresetcount>=0',N'resetcountbetween0and255')
    BEGIN PRINT N'REVIEW_MonsterHuntEntryReceipt_OWNED_RESETCOUNT_CHECK_DEFINITION_NOT_RECOGNIZED'; RETURN; END;
    IF EXISTS
    (SELECT 1 FROM sys.columns C WHERE C.object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt')
     AND C.name=N'ResetCount' AND C.default_object_id<>0
     AND NOT EXISTS(SELECT 1 FROM sys.default_constraints D WHERE D.object_id=C.default_object_id))
    BEGIN PRINT N'REVIEW_MonsterHuntEntryReceipt_LEGACY_BOUND_DEFAULT_NOT_CHANGED'; RETURN; END;
END;
IF OBJECT_ID(N'dbo.AbyssInvasionDailyAccount',N'U') IS NOT NULL
BEGIN
    IF NOT EXISTS
    (SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount')
     AND name=N'ResetCount' AND system_type_id IN (48,52,56,127)
     AND user_type_id=system_type_id AND is_nullable=0)
    BEGIN PRINT N'REVIEW_AbyssInvasionDailyAccount_ResetCount_MUST_BE_NOT_NULL_STANDARD_INTEGER'; RETURN; END;
    -- A custom check is not silently dropped. Only this feature's owned
    -- nonnegative/old 0..255 ResetCount check may be replaced.
    IF EXISTS
    (SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount')
     AND definition COLLATE Latin1_General_CI_AS LIKE N'%ResetCount%'
     AND name<>N'CK_AIDA_ResetCount')
    BEGIN PRINT N'REVIEW_AbyssInvasionDailyAccount_CUSTOM_RESETCOUNT_CHECK_NOT_CHANGED'; RETURN; END;
    DECLARE @PF_AIDA_Definition NVARCHAR(MAX);
    SELECT @PF_AIDA_Definition=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount') AND name=N'CK_AIDA_ResetCount';
    SET @PF_AIDA_Definition=LOWER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(@PF_AIDA_Definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),CHAR(9),N''),CHAR(10),N''),CHAR(13),N''));
    IF @PF_AIDA_Definition IS NOT NULL AND @PF_AIDA_Definition NOT IN
       (N'resetcount>=0',N'resetcount>=0andresetcount<=255',
        N'resetcount<=255andresetcount>=0',N'resetcountbetween0and255')
    BEGIN PRINT N'REVIEW_AbyssInvasionDailyAccount_OWNED_RESETCOUNT_CHECK_DEFINITION_NOT_RECOGNIZED'; RETURN; END;
    IF EXISTS
    (SELECT 1 FROM sys.columns C WHERE C.object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount')
     AND C.name=N'ResetCount' AND C.default_object_id<>0
     AND NOT EXISTS(SELECT 1 FROM sys.default_constraints D WHERE D.object_id=C.default_object_id))
    BEGIN PRINT N'REVIEW_AbyssInvasionDailyAccount_LEGACY_BOUND_DEFAULT_NOT_CHANGED'; RETURN; END;
END;
IF OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt',N'U') IS NOT NULL
BEGIN
    IF NOT EXISTS
    (SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt')
     AND name=N'ResetCount' AND system_type_id IN (48,52,56,127)
     AND user_type_id=system_type_id AND is_nullable=0)
    BEGIN PRINT N'REVIEW_AbyssInvasionEntryReceipt_ResetCount_MUST_BE_NOT_NULL_STANDARD_INTEGER'; RETURN; END;
    -- A custom check is not silently dropped. Only this feature's owned
    -- nonnegative/old 0..255 ResetCount check may be replaced.
    IF EXISTS
    (SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt')
     AND definition COLLATE Latin1_General_CI_AS LIKE N'%ResetCount%'
     AND name<>N'CK_AIDR_ResetCount')
    BEGIN PRINT N'REVIEW_AbyssInvasionEntryReceipt_CUSTOM_RESETCOUNT_CHECK_NOT_CHANGED'; RETURN; END;
    DECLARE @PF_AIDR_Definition NVARCHAR(MAX);
    SELECT @PF_AIDR_Definition=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt') AND name=N'CK_AIDR_ResetCount';
    SET @PF_AIDR_Definition=LOWER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(@PF_AIDR_Definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),CHAR(9),N''),CHAR(10),N''),CHAR(13),N''));
    IF @PF_AIDR_Definition IS NOT NULL AND @PF_AIDR_Definition NOT IN
       (N'resetcount>=0',N'resetcount>=0andresetcount<=255',
        N'resetcount<=255andresetcount>=0',N'resetcountbetween0and255')
    BEGIN PRINT N'REVIEW_AbyssInvasionEntryReceipt_OWNED_RESETCOUNT_CHECK_DEFINITION_NOT_RECOGNIZED'; RETURN; END;
    IF EXISTS
    (SELECT 1 FROM sys.columns C WHERE C.object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt')
     AND C.name=N'ResetCount' AND C.default_object_id<>0
     AND NOT EXISTS(SELECT 1 FROM sys.default_constraints D WHERE D.object_id=C.default_object_id))
    BEGIN PRINT N'REVIEW_AbyssInvasionEntryReceipt_LEGACY_BOUND_DEFAULT_NOT_CHANGED'; RETURN; END;
END;
BEGIN TRY
    BEGIN TRANSACTION;
IF OBJECT_ID(N'dbo.MonsterHuntDailyAccount',N'U') IS NOT NULL
BEGIN
    DECLARE @MG_MHDA_Type INT,@MG_MHDA_Check NVARCHAR(MAX);
    SELECT @MG_MHDA_Type=system_type_id FROM sys.columns
     WHERE object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount') AND name=N'ResetCount';
    SELECT @MG_MHDA_Check=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount') AND name=N'CK_MHDA_ResetCount';
    -- Remove the owned old upper cap; a check also has to be detached while
    -- changing its column type. Existing values are never reset or replaced.
    IF @MG_MHDA_Type<>127 OR @MG_MHDA_Check LIKE N'%255%'
    BEGIN
        IF @MG_MHDA_Check IS NOT NULL
            EXEC(N'ALTER TABLE dbo.MonsterHuntDailyAccount DROP CONSTRAINT [CK_MHDA_ResetCount]');
        IF @MG_MHDA_Type<>127
        BEGIN
            DECLARE @MG_MHDA_DefaultName SYSNAME,@MG_MHDA_DefaultDefinition NVARCHAR(MAX),@MG_MHDA_Ddl NVARCHAR(MAX);
            SELECT @MG_MHDA_DefaultName=D.name,@MG_MHDA_DefaultDefinition=D.definition
              FROM sys.default_constraints D JOIN sys.columns C
                ON C.object_id=D.parent_object_id AND C.column_id=D.parent_column_id
             WHERE C.object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount') AND C.name=N'ResetCount';
            -- SQL Server requires detaching this column's default before a
            -- type change; restore its exact name/definition in the same txn.
            IF @MG_MHDA_DefaultName IS NOT NULL
            BEGIN
                SET @MG_MHDA_Ddl=N'ALTER TABLE dbo.MonsterHuntDailyAccount DROP CONSTRAINT '+QUOTENAME(@MG_MHDA_DefaultName);
                EXEC(@MG_MHDA_Ddl);
            END;
            EXEC(N'ALTER TABLE dbo.MonsterHuntDailyAccount ALTER COLUMN ResetCount BIGINT NOT NULL');
            IF @MG_MHDA_DefaultName IS NOT NULL
            BEGIN
                SET @MG_MHDA_Ddl=N'ALTER TABLE dbo.MonsterHuntDailyAccount ADD CONSTRAINT '+QUOTENAME(@MG_MHDA_DefaultName)+
                     N' DEFAULT '+@MG_MHDA_DefaultDefinition+N' FOR ResetCount';
                EXEC(@MG_MHDA_Ddl);
            END;
        END;
    END;
    IF NOT EXISTS (SELECT 1 FROM sys.check_constraints
                   WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntDailyAccount') AND name=N'CK_MHDA_ResetCount')
        EXEC(N'ALTER TABLE dbo.MonsterHuntDailyAccount WITH CHECK ADD CONSTRAINT [CK_MHDA_ResetCount] CHECK(ResetCount>=0)');
    ELSE
        EXEC(N'ALTER TABLE dbo.MonsterHuntDailyAccount WITH CHECK CHECK CONSTRAINT [CK_MHDA_ResetCount]');
END;
IF OBJECT_ID(N'dbo.MonsterHuntEntryReceipt',N'U') IS NOT NULL
BEGIN
    DECLARE @MG_MHDR_Type INT,@MG_MHDR_Check NVARCHAR(MAX);
    SELECT @MG_MHDR_Type=system_type_id FROM sys.columns
     WHERE object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt') AND name=N'ResetCount';
    SELECT @MG_MHDR_Check=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt') AND name=N'CK_MHDR_ResetCount';
    -- Remove the owned old upper cap; a check also has to be detached while
    -- changing its column type. Existing values are never reset or replaced.
    IF @MG_MHDR_Type<>127 OR @MG_MHDR_Check LIKE N'%255%'
    BEGIN
        IF @MG_MHDR_Check IS NOT NULL
            EXEC(N'ALTER TABLE dbo.MonsterHuntEntryReceipt DROP CONSTRAINT [CK_MHDR_ResetCount]');
        IF @MG_MHDR_Type<>127
        BEGIN
            DECLARE @MG_MHDR_DefaultName SYSNAME,@MG_MHDR_DefaultDefinition NVARCHAR(MAX),@MG_MHDR_Ddl NVARCHAR(MAX);
            SELECT @MG_MHDR_DefaultName=D.name,@MG_MHDR_DefaultDefinition=D.definition
              FROM sys.default_constraints D JOIN sys.columns C
                ON C.object_id=D.parent_object_id AND C.column_id=D.parent_column_id
             WHERE C.object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt') AND C.name=N'ResetCount';
            -- SQL Server requires detaching this column's default before a
            -- type change; restore its exact name/definition in the same txn.
            IF @MG_MHDR_DefaultName IS NOT NULL
            BEGIN
                SET @MG_MHDR_Ddl=N'ALTER TABLE dbo.MonsterHuntEntryReceipt DROP CONSTRAINT '+QUOTENAME(@MG_MHDR_DefaultName);
                EXEC(@MG_MHDR_Ddl);
            END;
            EXEC(N'ALTER TABLE dbo.MonsterHuntEntryReceipt ALTER COLUMN ResetCount BIGINT NOT NULL');
            IF @MG_MHDR_DefaultName IS NOT NULL
            BEGIN
                SET @MG_MHDR_Ddl=N'ALTER TABLE dbo.MonsterHuntEntryReceipt ADD CONSTRAINT '+QUOTENAME(@MG_MHDR_DefaultName)+
                     N' DEFAULT '+@MG_MHDR_DefaultDefinition+N' FOR ResetCount';
                EXEC(@MG_MHDR_Ddl);
            END;
        END;
    END;
    IF NOT EXISTS (SELECT 1 FROM sys.check_constraints
                   WHERE parent_object_id=OBJECT_ID(N'dbo.MonsterHuntEntryReceipt') AND name=N'CK_MHDR_ResetCount')
        EXEC(N'ALTER TABLE dbo.MonsterHuntEntryReceipt WITH CHECK ADD CONSTRAINT [CK_MHDR_ResetCount] CHECK(ResetCount>=0)');
    ELSE
        EXEC(N'ALTER TABLE dbo.MonsterHuntEntryReceipt WITH CHECK CHECK CONSTRAINT [CK_MHDR_ResetCount]');
END;
EXEC(N'ALTER PROCEDURE dbo.usp_MonsterHuntGetDaily
    @UserNum INT,@DailyLimit TINYINT=2,@ResetLimit TINYINT=1,@ResetUnlimited BIT=1
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    IF @UserNum IS NULL OR @UserNum<=0 OR @DailyLimit IS NULL OR @DailyLimit=0 OR @ResetUnlimited IS NULL OR (@ResetUnlimited=0 AND @ResetLimit IS NULL)
    BEGIN SELECT 0 AS Remaining,0 AS ResetRemaining; RETURN; END;
    DECLARE @Remaining INT=0,@ResetRemaining INT=0;
    BEGIN TRY
        BEGIN TRANSACTION;
        IF NOT EXISTS (SELECT 1 FROM dbo.MonsterHuntDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
            INSERT dbo.MonsterHuntDailyAccount(UserNum,CounterDate) VALUES(@UserNum,@Today);
        UPDATE dbo.MonsterHuntDailyAccount WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
         WHERE UserNum=@UserNum AND CounterDate<>@Today;
        SELECT @Remaining=CASE WHEN EntryCount<@DailyLimit THEN @DailyLimit-EntryCount ELSE 0 END,
               @ResetRemaining=CASE WHEN @ResetUnlimited=1 THEN 0 WHEN ResetCount<@ResetLimit THEN @ResetLimit-ResetCount ELSE 0 END
          FROM dbo.MonsterHuntDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
        COMMIT TRANSACTION;
        SELECT @Remaining AS Remaining,@ResetRemaining AS ResetRemaining;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
EXEC(N'ALTER PROCEDURE dbo.usp_MonsterHuntResetDaily
    @UserNum INT,@ResetLimit TINYINT=1,@ResetUnlimited BIT=1
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    IF @UserNum IS NULL OR @UserNum<=0 OR @ResetUnlimited IS NULL OR (@ResetUnlimited=0 AND (@ResetLimit IS NULL OR @ResetLimit=0))
    BEGIN SELECT 0 AS Allowed; RETURN; END;
    DECLARE @Allowed INT=0;
    BEGIN TRY
        BEGIN TRANSACTION;
        IF NOT EXISTS (SELECT 1 FROM dbo.MonsterHuntDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
            INSERT dbo.MonsterHuntDailyAccount(UserNum,CounterDate) VALUES(@UserNum,@Today);
        UPDATE dbo.MonsterHuntDailyAccount WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
         WHERE UserNum=@UserNum AND CounterDate<>@Today;
        UPDATE dbo.MonsterHuntDailyAccount WITH(UPDLOCK)
           SET EntryCount=0,ResetCount=ResetCount+1,LastUpdate=GETDATE(),@Allowed=1
         WHERE UserNum=@UserNum AND ResetCount<9223372036854775807
           AND (@ResetUnlimited=1 OR ResetCount<@ResetLimit);
        COMMIT TRANSACTION;
        SELECT @Allowed AS Allowed;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
IF OBJECT_ID(N'dbo.AbyssInvasionDailyAccount',N'U') IS NOT NULL
BEGIN
    DECLARE @MG_AIDA_Type INT,@MG_AIDA_Check NVARCHAR(MAX);
    SELECT @MG_AIDA_Type=system_type_id FROM sys.columns
     WHERE object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount') AND name=N'ResetCount';
    SELECT @MG_AIDA_Check=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount') AND name=N'CK_AIDA_ResetCount';
    -- Remove the owned old upper cap; a check also has to be detached while
    -- changing its column type. Existing values are never reset or replaced.
    IF @MG_AIDA_Type<>127 OR @MG_AIDA_Check LIKE N'%255%'
    BEGIN
        IF @MG_AIDA_Check IS NOT NULL
            EXEC(N'ALTER TABLE dbo.AbyssInvasionDailyAccount DROP CONSTRAINT [CK_AIDA_ResetCount]');
        IF @MG_AIDA_Type<>127
        BEGIN
            DECLARE @MG_AIDA_DefaultName SYSNAME,@MG_AIDA_DefaultDefinition NVARCHAR(MAX),@MG_AIDA_Ddl NVARCHAR(MAX);
            SELECT @MG_AIDA_DefaultName=D.name,@MG_AIDA_DefaultDefinition=D.definition
              FROM sys.default_constraints D JOIN sys.columns C
                ON C.object_id=D.parent_object_id AND C.column_id=D.parent_column_id
             WHERE C.object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount') AND C.name=N'ResetCount';
            -- SQL Server requires detaching this column's default before a
            -- type change; restore its exact name/definition in the same txn.
            IF @MG_AIDA_DefaultName IS NOT NULL
            BEGIN
                SET @MG_AIDA_Ddl=N'ALTER TABLE dbo.AbyssInvasionDailyAccount DROP CONSTRAINT '+QUOTENAME(@MG_AIDA_DefaultName);
                EXEC(@MG_AIDA_Ddl);
            END;
            EXEC(N'ALTER TABLE dbo.AbyssInvasionDailyAccount ALTER COLUMN ResetCount BIGINT NOT NULL');
            IF @MG_AIDA_DefaultName IS NOT NULL
            BEGIN
                SET @MG_AIDA_Ddl=N'ALTER TABLE dbo.AbyssInvasionDailyAccount ADD CONSTRAINT '+QUOTENAME(@MG_AIDA_DefaultName)+
                     N' DEFAULT '+@MG_AIDA_DefaultDefinition+N' FOR ResetCount';
                EXEC(@MG_AIDA_Ddl);
            END;
        END;
    END;
    IF NOT EXISTS (SELECT 1 FROM sys.check_constraints
                   WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionDailyAccount') AND name=N'CK_AIDA_ResetCount')
        EXEC(N'ALTER TABLE dbo.AbyssInvasionDailyAccount WITH CHECK ADD CONSTRAINT [CK_AIDA_ResetCount] CHECK(ResetCount>=0)');
    ELSE
        EXEC(N'ALTER TABLE dbo.AbyssInvasionDailyAccount WITH CHECK CHECK CONSTRAINT [CK_AIDA_ResetCount]');
END;
IF OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt',N'U') IS NOT NULL
BEGIN
    DECLARE @MG_AIDR_Type INT,@MG_AIDR_Check NVARCHAR(MAX);
    SELECT @MG_AIDR_Type=system_type_id FROM sys.columns
     WHERE object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt') AND name=N'ResetCount';
    SELECT @MG_AIDR_Check=definition FROM sys.check_constraints
     WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt') AND name=N'CK_AIDR_ResetCount';
    -- Remove the owned old upper cap; a check also has to be detached while
    -- changing its column type. Existing values are never reset or replaced.
    IF @MG_AIDR_Type<>127 OR @MG_AIDR_Check LIKE N'%255%'
    BEGIN
        IF @MG_AIDR_Check IS NOT NULL
            EXEC(N'ALTER TABLE dbo.AbyssInvasionEntryReceipt DROP CONSTRAINT [CK_AIDR_ResetCount]');
        IF @MG_AIDR_Type<>127
        BEGIN
            DECLARE @MG_AIDR_DefaultName SYSNAME,@MG_AIDR_DefaultDefinition NVARCHAR(MAX),@MG_AIDR_Ddl NVARCHAR(MAX);
            SELECT @MG_AIDR_DefaultName=D.name,@MG_AIDR_DefaultDefinition=D.definition
              FROM sys.default_constraints D JOIN sys.columns C
                ON C.object_id=D.parent_object_id AND C.column_id=D.parent_column_id
             WHERE C.object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt') AND C.name=N'ResetCount';
            -- SQL Server requires detaching this column's default before a
            -- type change; restore its exact name/definition in the same txn.
            IF @MG_AIDR_DefaultName IS NOT NULL
            BEGIN
                SET @MG_AIDR_Ddl=N'ALTER TABLE dbo.AbyssInvasionEntryReceipt DROP CONSTRAINT '+QUOTENAME(@MG_AIDR_DefaultName);
                EXEC(@MG_AIDR_Ddl);
            END;
            EXEC(N'ALTER TABLE dbo.AbyssInvasionEntryReceipt ALTER COLUMN ResetCount BIGINT NOT NULL');
            IF @MG_AIDR_DefaultName IS NOT NULL
            BEGIN
                SET @MG_AIDR_Ddl=N'ALTER TABLE dbo.AbyssInvasionEntryReceipt ADD CONSTRAINT '+QUOTENAME(@MG_AIDR_DefaultName)+
                     N' DEFAULT '+@MG_AIDR_DefaultDefinition+N' FOR ResetCount';
                EXEC(@MG_AIDR_Ddl);
            END;
        END;
    END;
    IF NOT EXISTS (SELECT 1 FROM sys.check_constraints
                   WHERE parent_object_id=OBJECT_ID(N'dbo.AbyssInvasionEntryReceipt') AND name=N'CK_AIDR_ResetCount')
        EXEC(N'ALTER TABLE dbo.AbyssInvasionEntryReceipt WITH CHECK ADD CONSTRAINT [CK_AIDR_ResetCount] CHECK(ResetCount>=0)');
    ELSE
        EXEC(N'ALTER TABLE dbo.AbyssInvasionEntryReceipt WITH CHECK CHECK CONSTRAINT [CK_AIDR_ResetCount]');
END;
EXEC(N'ALTER PROCEDURE dbo.usp_AbyssInvasionGetDaily
    @UserNum INT,@DailyLimit TINYINT=3,@ResetLimit TINYINT=1,@ResetUnlimited BIT=1
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    IF @UserNum IS NULL OR @UserNum<=0 OR @DailyLimit IS NULL OR @DailyLimit=0 OR @ResetUnlimited IS NULL OR (@ResetUnlimited=0 AND @ResetLimit IS NULL)
    BEGIN SELECT 0 AS Remaining,0 AS ResetRemaining; RETURN; END;
    DECLARE @Remaining INT=0,@ResetRemaining INT=0;
    BEGIN TRY
        BEGIN TRANSACTION;
        IF NOT EXISTS (SELECT 1 FROM dbo.AbyssInvasionDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
            INSERT dbo.AbyssInvasionDailyAccount(UserNum,CounterDate) VALUES(@UserNum,@Today);
        UPDATE dbo.AbyssInvasionDailyAccount WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
         WHERE UserNum=@UserNum AND CounterDate<>@Today;
        SELECT @Remaining=CASE WHEN EntryCount<@DailyLimit THEN @DailyLimit-EntryCount ELSE 0 END,
               @ResetRemaining=CASE WHEN @ResetUnlimited=1 THEN 0 WHEN ResetCount<@ResetLimit THEN @ResetLimit-ResetCount ELSE 0 END
          FROM dbo.AbyssInvasionDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
        COMMIT TRANSACTION;
        SELECT @Remaining AS Remaining,@ResetRemaining AS ResetRemaining;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
EXEC(N'ALTER PROCEDURE dbo.usp_AbyssInvasionResetDaily
    @UserNum INT,@ResetLimit TINYINT=1,@ResetUnlimited BIT=1
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    IF @UserNum IS NULL OR @UserNum<=0 OR @ResetUnlimited IS NULL OR (@ResetUnlimited=0 AND (@ResetLimit IS NULL OR @ResetLimit=0))
    BEGIN SELECT 0 AS Allowed; RETURN; END;
    DECLARE @Allowed INT=0;
    BEGIN TRY
        BEGIN TRANSACTION;
        IF NOT EXISTS (SELECT 1 FROM dbo.AbyssInvasionDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
            INSERT dbo.AbyssInvasionDailyAccount(UserNum,CounterDate) VALUES(@UserNum,@Today);
        UPDATE dbo.AbyssInvasionDailyAccount WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
         WHERE UserNum=@UserNum AND CounterDate<>@Today;
        UPDATE dbo.AbyssInvasionDailyAccount WITH(UPDLOCK)
           SET EntryCount=0,ResetCount=ResetCount+1,LastUpdate=GETDATE(),@Allowed=1
         WHERE UserNum=@UserNum AND ResetCount<9223372036854775807
           AND (@ResetUnlimited=1 OR ResetCount<@ResetLimit);
        COMMIT TRANSACTION;
        SELECT @Allowed AS Allowed;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
    COMMIT TRANSACTION;
    PRINT N'PASS_DUNGEON_UNLIMITED_RESET_PATCH';
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
    THROW;
END CATCH;
