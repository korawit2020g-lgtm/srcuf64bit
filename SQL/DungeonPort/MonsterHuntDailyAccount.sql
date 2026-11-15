USE [RanUser];
SET NOCOUNT ON;
SET XACT_ABORT ON;
/* Unlimited reset cards are the default. Finite mode remains available with
   @ResetUnlimited=0. ResetCount is a BIGINT receipt epoch, never a wrapping byte.
   The quota day remains 00:00 Thailand (GETUTCDATE()+7), captured once per SP.
   This file is ONE batch: RETURN in a preflight stops all later changes.
   Do not split it into separate selections/batches when running in SSMS. */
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
BEGIN TRY
    BEGIN TRANSACTION;
IF OBJECT_ID(N'dbo.MonsterHuntDailyAccount', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MonsterHuntDailyAccount
    (
        UserNum       INT      NOT NULL,
        CounterDate   DATE     NOT NULL,
        EntryCount    TINYINT  NOT NULL CONSTRAINT DF_MHDA_EntryCount DEFAULT (0),
        ResetCount    BIGINT  NOT NULL CONSTRAINT DF_MHDA_ResetCount DEFAULT (0),
        LastUpdate    DATETIME NOT NULL CONSTRAINT DF_MHDA_LastUpdate DEFAULT (GETDATE()),
        CONSTRAINT PK_MonsterHuntDailyAccount PRIMARY KEY CLUSTERED (UserNum),
        CONSTRAINT CK_MHDA_EntryCount CHECK (EntryCount BETWEEN 0 AND 255),
        CONSTRAINT CK_MHDA_ResetCount CHECK (ResetCount>=0)
    );
END;
IF OBJECT_ID(N'dbo.MonsterHuntEntryReceipt', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.MonsterHuntEntryReceipt
    (
        Receipt       UNIQUEIDENTIFIER NOT NULL,
        UserNum       INT              NOT NULL,
        CounterDate   DATE             NOT NULL,
        ResetCount    BIGINT          NOT NULL,
        Refunded      BIT              NOT NULL CONSTRAINT DF_MHDR_Refunded DEFAULT (0),
        CreatedAt     DATETIME         NOT NULL CONSTRAINT DF_MHDR_CreatedAt DEFAULT (GETUTCDATE()),
        CONSTRAINT PK_MHDR PRIMARY KEY CLUSTERED (Receipt,UserNum),
        CONSTRAINT CK_MHDR_UserNum CHECK (UserNum>0),
        CONSTRAINT CK_MHDR_ResetCount CHECK (ResetCount>=0)
    );
END;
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
IF OBJECT_ID(N'dbo.usp_MonsterHuntGetDaily',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.usp_MonsterHuntGetDaily AS BEGIN SET NOCOUNT ON; RETURN; END');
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
IF OBJECT_ID(N'dbo.usp_MonsterHuntConsumeEntry',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.usp_MonsterHuntConsumeEntry AS BEGIN SET NOCOUNT ON; RETURN; END');
EXEC(N'ALTER PROCEDURE dbo.usp_MonsterHuntConsumeEntry
    @UserNum INT,@DailyLimit TINYINT=2
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    -- Compatibility only. New room creation uses ConsumeParty with a receipt.
    IF @UserNum IS NULL OR @UserNum<=0 OR @DailyLimit IS NULL OR @DailyLimit=0
    BEGIN SELECT 0 AS Allowed,0 AS Remaining; RETURN; END;
    DECLARE @Allowed INT=0,@Remaining INT=0;
    BEGIN TRY
        BEGIN TRANSACTION;
        IF NOT EXISTS (SELECT 1 FROM dbo.MonsterHuntDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
            INSERT dbo.MonsterHuntDailyAccount(UserNum,CounterDate) VALUES(@UserNum,@Today);
        UPDATE dbo.MonsterHuntDailyAccount WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
         WHERE UserNum=@UserNum AND CounterDate<>@Today;
        UPDATE dbo.MonsterHuntDailyAccount WITH(UPDLOCK)
           SET EntryCount=EntryCount+1,LastUpdate=GETDATE(),@Allowed=1
         WHERE UserNum=@UserNum AND EntryCount<@DailyLimit;
        SELECT @Remaining=CASE WHEN EntryCount<@DailyLimit THEN @DailyLimit-EntryCount ELSE 0 END
          FROM dbo.MonsterHuntDailyAccount WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;
        COMMIT TRANSACTION;
        SELECT @Allowed AS Allowed,@Remaining AS Remaining;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
IF OBJECT_ID(N'dbo.usp_MonsterHuntConsumeParty',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.usp_MonsterHuntConsumeParty AS BEGIN SET NOCOUNT ON; RETURN; END');
EXEC(N'ALTER PROCEDURE dbo.usp_MonsterHuntConsumeParty
    @User1 INT,@User2 INT=0,@User3 INT=0,@User4 INT=0,
    @User5 INT=0,@User6 INT=0,@User7 INT=0,@User8 INT=0,
    @DailyLimit TINYINT=2,@Receipt UNIQUEIDENTIFIER=NULL
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    -- Zero pads an unused member slot. Every supplied account must be positive.
    IF @Receipt IS NULL OR @Receipt=''00000000-0000-0000-0000-000000000000'' OR @User1 IS NULL OR @User2 IS NULL OR @User3 IS NULL OR @User4 IS NULL OR @User5 IS NULL OR @User6 IS NULL OR @User7 IS NULL OR @User8 IS NULL OR @User1<=0 OR @User2<0 OR @User3<0 OR @User4<0 OR @User5<0 OR @User6<0 OR @User7<0 OR @User8<0
    BEGIN SELECT 0 AS Allowed; RETURN; END;
    DECLARE @Party TABLE(UserNum INT NOT NULL PRIMARY KEY);
    INSERT @Party(UserNum)
    SELECT UserNum FROM
    (SELECT @User1 UserNum UNION SELECT @User2 UNION SELECT @User3 UNION SELECT @User4
     UNION SELECT @User5 UNION SELECT @User6 UNION SELECT @User7 UNION SELECT @User8) U
     WHERE UserNum>0;
    DECLARE @PartyCount INT=(SELECT COUNT(*) FROM @Party);
    IF @PartyCount<1 OR @PartyCount>8
    BEGIN SELECT 0 AS Allowed; RETURN; END;
    SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;
    IF @DailyLimit IS NULL OR @DailyLimit=0 BEGIN SELECT 0 AS Allowed; RETURN; END;
    BEGIN TRY
        BEGIN TRANSACTION;
        -- This range lock serializes both first use and retries of the GUID.
        DECLARE @ReceiptRows INT=0;
        SELECT @ReceiptRows=COUNT(*) FROM dbo.MonsterHuntEntryReceipt WITH(UPDLOCK,HOLDLOCK)
         WHERE Receipt=@Receipt;
        IF @ReceiptRows>0
        BEGIN
            IF EXISTS
            (SELECT UserNum FROM dbo.MonsterHuntEntryReceipt WHERE Receipt=@Receipt
             EXCEPT SELECT UserNum FROM @Party)
            OR EXISTS
            (SELECT UserNum FROM @Party
             EXCEPT SELECT UserNum FROM dbo.MonsterHuntEntryReceipt WHERE Receipt=@Receipt)
            BEGIN ROLLBACK TRANSACTION; SELECT 0 AS Allowed; RETURN; END;
            -- A retry is allowed only in the original day and reset epoch.
            IF EXISTS
            (
                SELECT 1 FROM dbo.MonsterHuntEntryReceipt R
                LEFT JOIN dbo.MonsterHuntDailyAccount D WITH(UPDLOCK,HOLDLOCK) ON D.UserNum=R.UserNum
                WHERE R.Receipt=@Receipt AND
                (R.Refunded=1 OR R.CounterDate<>@Today OR D.UserNum IS NULL
                 OR D.CounterDate<>R.CounterDate OR D.ResetCount<>R.ResetCount)
            )
            BEGIN ROLLBACK TRANSACTION; SELECT 0 AS Allowed; RETURN; END;
            COMMIT TRANSACTION;
            SELECT 1 AS Allowed;
            RETURN;
        END;
        INSERT dbo.MonsterHuntDailyAccount(UserNum,CounterDate)
        SELECT P.UserNum,@Today FROM @Party P
         WHERE NOT EXISTS
         (SELECT 1 FROM dbo.MonsterHuntDailyAccount D WITH(UPDLOCK,HOLDLOCK) WHERE D.UserNum=P.UserNum);
        UPDATE D WITH(UPDLOCK)
           SET CounterDate=@Today,EntryCount=0,ResetCount=0,LastUpdate=GETDATE()
          FROM dbo.MonsterHuntDailyAccount D JOIN @Party P ON P.UserNum=D.UserNum
         WHERE D.CounterDate<>@Today;
        -- Validate every distinct account before changing any entry count.
        IF EXISTS
        (
            SELECT 1 FROM dbo.MonsterHuntDailyAccount D WITH(UPDLOCK,HOLDLOCK)
            JOIN @Party P ON P.UserNum=D.UserNum WHERE D.EntryCount>=@DailyLimit
        )
        BEGIN ROLLBACK TRANSACTION; SELECT 0 AS Allowed; RETURN; END;
        UPDATE D SET EntryCount=EntryCount+1,LastUpdate=GETDATE()
          FROM dbo.MonsterHuntDailyAccount D JOIN @Party P ON P.UserNum=D.UserNum;
        INSERT dbo.MonsterHuntEntryReceipt(Receipt,UserNum,CounterDate,ResetCount)
        SELECT @Receipt,D.UserNum,@Today,D.ResetCount
          FROM dbo.MonsterHuntDailyAccount D JOIN @Party P ON P.UserNum=D.UserNum;
        COMMIT TRANSACTION;
        SELECT 1 AS Allowed;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
IF OBJECT_ID(N'dbo.usp_MonsterHuntRefundParty',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.usp_MonsterHuntRefundParty AS BEGIN SET NOCOUNT ON; RETURN; END');
EXEC(N'ALTER PROCEDURE dbo.usp_MonsterHuntRefundParty
    @User1 INT,@User2 INT=0,@User3 INT=0,@User4 INT=0,
    @User5 INT=0,@User6 INT=0,@User7 INT=0,@User8 INT=0,
    @Receipt UNIQUEIDENTIFIER=NULL
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    DECLARE @Today DATE=CONVERT(DATE,DATEADD(HOUR,7,GETUTCDATE()));
    -- Zero pads an unused member slot. Every supplied account must be positive.
    IF @Receipt IS NULL OR @Receipt=''00000000-0000-0000-0000-000000000000'' OR @User1 IS NULL OR @User2 IS NULL OR @User3 IS NULL OR @User4 IS NULL OR @User5 IS NULL OR @User6 IS NULL OR @User7 IS NULL OR @User8 IS NULL OR @User1<=0 OR @User2<0 OR @User3<0 OR @User4<0 OR @User5<0 OR @User6<0 OR @User7<0 OR @User8<0
    BEGIN SELECT 0 AS Refunded; RETURN; END;
    DECLARE @Party TABLE(UserNum INT NOT NULL PRIMARY KEY);
    INSERT @Party(UserNum)
    SELECT UserNum FROM
    (SELECT @User1 UserNum UNION SELECT @User2 UNION SELECT @User3 UNION SELECT @User4
     UNION SELECT @User5 UNION SELECT @User6 UNION SELECT @User7 UNION SELECT @User8) U
     WHERE UserNum>0;
    DECLARE @PartyCount INT=(SELECT COUNT(*) FROM @Party);
    IF @PartyCount<1 OR @PartyCount>8
    BEGIN SELECT 0 AS Refunded; RETURN; END;
    SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;
    BEGIN TRY
        BEGIN TRANSACTION;
        DECLARE @ReceiptRows INT=0;
        SELECT @ReceiptRows=COUNT(*) FROM dbo.MonsterHuntEntryReceipt WITH(UPDLOCK,HOLDLOCK)
         WHERE Receipt=@Receipt;
        IF @ReceiptRows=0 OR EXISTS
            (SELECT UserNum FROM dbo.MonsterHuntEntryReceipt WHERE Receipt=@Receipt
             EXCEPT SELECT UserNum FROM @Party)
            OR EXISTS
            (SELECT UserNum FROM @Party
             EXCEPT SELECT UserNum FROM dbo.MonsterHuntEntryReceipt WHERE Receipt=@Receipt)
        BEGIN ROLLBACK TRANSACTION; SELECT 0 AS Refunded; RETURN; END;
        -- Never refund a later day or a counter replenished by a reset card.
        UPDATE D WITH(UPDLOCK)
           SET EntryCount=CASE WHEN D.EntryCount>0 THEN D.EntryCount-1 ELSE 0 END,
               LastUpdate=GETDATE()
          FROM dbo.MonsterHuntDailyAccount D
          JOIN dbo.MonsterHuntEntryReceipt R ON R.UserNum=D.UserNum AND R.Receipt=@Receipt
          JOIN @Party P ON P.UserNum=D.UserNum
         WHERE R.Refunded=0 AND R.CounterDate=@Today AND D.CounterDate=R.CounterDate
           AND D.ResetCount=R.ResetCount;
        -- Stale day/reset receipts are closed too; their charge was already
        -- cleared by the daily boundary/reset and must never be applied again.
        UPDATE dbo.MonsterHuntEntryReceipt SET Refunded=1 WHERE Receipt=@Receipt AND Refunded=0;
        COMMIT TRANSACTION;
        SELECT 1 AS Refunded;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        THROW;
    END CATCH
END');
IF OBJECT_ID(N'dbo.usp_MonsterHuntResetDaily',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.usp_MonsterHuntResetDaily AS BEGIN SET NOCOUNT ON; RETURN; END');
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
    COMMIT TRANSACTION;
    PRINT N'PASS_MONSTERHUNT_DAILY_AND_UNLIMITED_RESET_READY';
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
    THROW;
END CATCH;
