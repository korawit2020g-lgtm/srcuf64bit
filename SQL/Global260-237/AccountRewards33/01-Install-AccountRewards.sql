-- SQL Server 2005 compatible. Install only in the selected game database.
-- New installations remain disabled. This script does not grant rewards.
:ON ERROR EXIT
USE [RanGame1];
GO
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF DB_NAME()<>N'RanGame1'
BEGIN
    RAISERROR('AccountRewards33: selected database is not RanGame1.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL OR
   (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ChaInfo')
    AND name IN(N'ChaNum',N'UserNum',N'ChaLevel',N'ChaClass',N'ChaDeleted')
    AND system_type_id=56 AND is_nullable=0)<>5 OR
   NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ChaInfo')
       AND name=N'ChaInven' AND system_type_id=34) OR
   NOT EXISTS(SELECT 1 FROM sys.indexes i JOIN sys.index_columns ic
       ON i.object_id=ic.object_id AND i.index_id=ic.index_id
       JOIN sys.columns c ON c.object_id=ic.object_id AND c.column_id=ic.column_id
       WHERE i.object_id=OBJECT_ID(N'dbo.ChaInfo') AND i.is_unique=1
       AND ic.key_ordinal=1 AND c.name=N'ChaNum'
       AND NOT EXISTS(SELECT 1 FROM sys.index_columns k WHERE k.object_id=i.object_id
           AND k.index_id=i.index_id AND k.key_ordinal>1))
BEGIN
    RAISERROR('AccountRewards33: incompatible dbo.ChaInfo schema; nothing installed.',16,1);
    RETURN;
END;
BEGIN TRY
    BEGIN TRANSACTION;
    IF OBJECT_ID(N'dbo.UFAccountRewardSettings',N'U') IS NULL
        CREATE TABLE dbo.UFAccountRewardSettings
        (
            ID int NOT NULL CONSTRAINT PK_UFAccountRewardSettings PRIMARY KEY,
            Enabled bit NOT NULL CONSTRAINT DF_UFAccountRewardSettings_Enabled DEFAULT(0),
            SchemaVersion int NOT NULL CONSTRAINT DF_UFAccountRewardSettings_Version DEFAULT(1),
            CONSTRAINT CK_UFAccountRewardSettings_ID CHECK(ID=1),
            CONSTRAINT CK_UFAccountRewardSettings_Version CHECK(SchemaVersion=1)
        );
    IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardSettings')
        AND name IN(N'ID',N'SchemaVersion') AND system_type_id=56 AND is_nullable=0)<>2 OR
       NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardSettings')
        AND name=N'Enabled' AND system_type_id=104 AND is_nullable=0)
        RAISERROR('AccountRewards33: incompatible settings table.',16,1);
    IF NOT EXISTS(SELECT 1 FROM dbo.UFAccountRewardSettings WHERE ID=1)
        INSERT dbo.UFAccountRewardSettings(ID,Enabled,SchemaVersion) VALUES(1,0,1);
    IF EXISTS(SELECT 1 FROM dbo.UFAccountRewardSettings WHERE ID<>1 OR SchemaVersion<>1)
        RAISERROR('AccountRewards33: incompatible settings version.',16,1);

    IF OBJECT_ID(N'dbo.UFAccountRewardCharacter',N'U') IS NULL
        CREATE TABLE dbo.UFAccountRewardCharacter
        (
            ChaNum int NOT NULL CONSTRAINT PK_UFAccountRewardCharacter PRIMARY KEY,
            UserNum int NOT NULL,
            Generation int NOT NULL,
            CONSTRAINT CK_UFAccountRewardCharacter_Identity CHECK(ChaNum>0 AND UserNum>0),
            CONSTRAINT CK_UFAccountRewardCharacter_Generation CHECK(Generation>=0)
        );
    IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardCharacter')
        AND name IN(N'ChaNum',N'UserNum',N'Generation') AND system_type_id=56 AND is_nullable=0)<>3
        RAISERROR('AccountRewards33: incompatible character generation table.',16,1);

    IF OBJECT_ID(N'dbo.UFAccountRewardClaim',N'U') IS NULL
        CREATE TABLE dbo.UFAccountRewardClaim
        (
            UserNum int NOT NULL,
            RewardKey int NOT NULL,
            Operation uniqueidentifier NOT NULL,
            ChaNum int NOT NULL,
            Generation int NOT NULL,
            GrantedAtUTC datetime NOT NULL CONSTRAINT DF_UFAccountRewardClaim_UTC DEFAULT(GETUTCDATE()),
            BeforeBytes int NOT NULL,
            AfterBytes int NOT NULL,
            BeforeInventory varbinary(max) NOT NULL,
            AfterInventory varbinary(max) NOT NULL,
            CONSTRAINT PK_UFAccountRewardClaim PRIMARY KEY(UserNum,RewardKey),
            CONSTRAINT UQ_UFAccountRewardClaim_Operation UNIQUE(Operation),
            CONSTRAINT CK_UFAccountRewardClaim_Identity CHECK(UserNum>0 AND ChaNum>0),
            CONSTRAINT CK_UFAccountRewardClaim_Key CHECK(RewardKey IN(195,260)),
            CONSTRAINT CK_UFAccountRewardClaim_Generation CHECK(Generation>0),
            CONSTRAINT CK_UFAccountRewardClaim_Blobs CHECK(BeforeBytes>0 AND AfterBytes>0
                AND BeforeBytes<=16777216 AND AfterBytes<=16777216
                AND DATALENGTH(BeforeInventory)=BeforeBytes AND DATALENGTH(AfterInventory)=AfterBytes),
            CONSTRAINT CK_UFAccountRewardClaim_Operation CHECK(Operation<>'00000000-0000-0000-0000-000000000000')
        );
    IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim')
        AND name IN(N'UserNum',N'RewardKey',N'ChaNum',N'Generation',N'BeforeBytes',N'AfterBytes')
        AND system_type_id=56 AND is_nullable=0)<>6 OR
       NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim')
           AND name=N'Operation' AND system_type_id=36 AND is_nullable=0) OR
       (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim')
        AND name IN(N'BeforeInventory',N'AfterInventory') AND system_type_id=165
        AND max_length=-1 AND is_nullable=0)<>2 OR
       NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim')
           AND name=N'GrantedAtUTC' AND system_type_id=61 AND is_nullable=0)
        RAISERROR('AccountRewards33: incompatible receipt table.',16,1);
    IF NOT EXISTS(SELECT 1 FROM sys.indexes i
        WHERE i.object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim') AND i.name=N'PK_UFAccountRewardClaim'
        AND i.is_primary_key=1 AND
        (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=2
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
            WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'UserNum')
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
            WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=2 AND c.name=N'RewardKey')) OR
       NOT EXISTS(SELECT 1 FROM sys.indexes i
        WHERE i.object_id=OBJECT_ID(N'dbo.UFAccountRewardClaim') AND i.name=N'UQ_UFAccountRewardClaim_Operation'
        AND i.is_unique=1 AND
        (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
            WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'Operation')) OR
       NOT EXISTS(SELECT 1 FROM sys.indexes i
        WHERE i.object_id=OBJECT_ID(N'dbo.UFAccountRewardCharacter') AND i.name=N'PK_UFAccountRewardCharacter'
        AND i.is_primary_key=1 AND
        (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
            WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ChaNum')) OR
       NOT EXISTS(SELECT 1 FROM sys.indexes i
        WHERE i.object_id=OBJECT_ID(N'dbo.UFAccountRewardSettings') AND i.name=N'PK_UFAccountRewardSettings'
        AND i.is_primary_key=1 AND
        (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id
            WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ID'))
        RAISERROR('AccountRewards33: required receipt/generation keys are missing.',16,1);
    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
    DECLARE @message nvarchar(2048);
    SET @message=ERROR_MESSAGE();
    RAISERROR('%s',16,1,@message);
    RETURN;
END CATCH;
GO
IF OBJECT_ID(N'dbo.UFAccountRewardSettings',N'U') IS NULL OR
   OBJECT_ID(N'dbo.UFAccountRewardCharacter',N'U') IS NULL OR
   OBJECT_ID(N'dbo.UFAccountRewardClaim',N'U') IS NULL
BEGIN
    RAISERROR('AccountRewards33: installation prerequisites missing.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.sp_UFAccountReward',N'P') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_UFAccountReward AS SELECT CAST(7 AS int) AS Result,CAST(0 AS int) AS Generation;');
GO
ALTER PROCEDURE dbo.sp_UFAccountReward
    @UserNum int,
    @ChaNum int,
    @RewardKey int,
    @Operation uniqueidentifier,
    @Mode int,
    @Generation int,
    @Class int,
    @Before varbinary(max),
    @After varbinary(max)
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    -- Result: 0 Success,1 Disabled,2 LowLevel,3 AlreadyClaimed,4 InvalidClass,
    -- 5 NoSpace(native only),6 Busy,7 DatabaseError,8 Indeterminate(client only),
    -- 9 InvalidRequest,10 DataMismatch,11 NotFound.
    DECLARE @result int,@current int,@lockResult int,@gotSession bit,@mutated bit;
    DECLARE @resource nvarchar(255),@accountResource nvarchar(255),@enabled bit;
    DECLARE @owner int,@level int,@storedClass int,@deleted int,@inventory varbinary(max);
    DECLARE @generationOwner int,@receiptOperation uniqueidentifier,@receiptCharacter int,@receiptGeneration int;
    SET @result=9; SET @current=0; SET @gotSession=0; SET @mutated=0;
    -- The procedure must own its commit; an ambient transaction could later undo a reported success.
    IF @@TRANCOUNT<>0 OR @UserNum IS NULL OR @UserNum<=0 OR @ChaNum IS NULL OR @ChaNum<=0
       OR @RewardKey IS NULL OR @RewardKey NOT IN(195,260) OR @Mode IS NULL OR @Mode NOT IN(0,1)
       OR @Operation IS NULL OR @Operation='00000000-0000-0000-0000-000000000000'
    BEGIN
        SELECT @result AS Result,@current AS Generation;
        RETURN;
    END;
    SET @resource=N'UFRebirth.Character.'+CONVERT(nvarchar(20),@ChaNum);
    SET @accountResource=N'UFAccountReward.Account.'+CONVERT(nvarchar(20),@UserNum);
    BEGIN TRY
        -- Caller normally already owns this Session lock. Acquire one reentrant count,
        -- and release precisely this count below; never release the caller's count.
        EXEC @lockResult=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
            @LockOwner='Session',@LockTimeout=0,@DbPrincipal='public';
        IF @lockResult<0
        BEGIN
            SET @result=6;
            GOTO Finish;
        END;
        SET @gotSession=1;
        BEGIN TRANSACTION;
        EXEC @lockResult=sys.sp_getapplock @Resource=@accountResource,@LockMode='Exclusive',
            @LockOwner='Transaction',@LockTimeout=5000,@DbPrincipal='public';
        IF @lockResult<0
        BEGIN
            SET @result=6;
            GOTO TransactionEnd;
        END;
        SELECT @generationOwner=UserNum,@current=Generation
            FROM dbo.UFAccountRewardCharacter WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ChaNum;
        IF @generationOwner IS NOT NULL AND @generationOwner<>@UserNum
        BEGIN
            SET @result=10;
            GOTO TransactionEnd;
        END;
        -- Durable receipt replay precedes Enabled, current level/class and blob checks.
        SELECT @receiptOperation=Operation,@receiptCharacter=ChaNum,@receiptGeneration=Generation
            FROM dbo.UFAccountRewardClaim WHERE UserNum=@UserNum AND RewardKey=@RewardKey;
        IF @receiptOperation IS NOT NULL
        BEGIN
            IF @receiptOperation=@Operation AND @receiptCharacter=@ChaNum
            BEGIN
                SET @result=0; SET @current=@receiptGeneration;
            END
            ELSE IF @receiptOperation=@Operation SET @result=9;
            ELSE SET @result=3;
            GOTO TransactionEnd;
        END;
        IF EXISTS(SELECT 1 FROM dbo.UFAccountRewardClaim WHERE Operation=@Operation)
        BEGIN
            SET @result=9;
            GOTO TransactionEnd;
        END;
        SELECT @owner=UserNum,@level=ChaLevel,@storedClass=ChaClass,@deleted=ChaDeleted,
            @inventory=CONVERT(varbinary(max),ChaInven)
            FROM dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ChaNum;
        IF @owner IS NULL OR @owner<>@UserNum OR @deleted<>0
        BEGIN
            SET @result=9;
            GOTO TransactionEnd;
        END;
        IF @Mode=1
        BEGIN
            SET @result=11;
            GOTO TransactionEnd;
        END;
        SELECT @enabled=Enabled FROM dbo.UFAccountRewardSettings WITH(HOLDLOCK)
            WHERE ID=1 AND SchemaVersion=1;
        IF @enabled IS NULL OR @enabled=0
        BEGIN
            SET @result=1;
            GOTO TransactionEnd;
        END;
        IF @Class IS NULL OR @Class NOT IN(1,2,4,8,64,128,256,512,1024,2048) OR @storedClass<>@Class
        BEGIN
            SET @result=4;
            GOTO TransactionEnd;
        END;
        IF @level<@RewardKey
        BEGIN
            SET @result=2;
            GOTO TransactionEnd;
        END;
        IF @Generation IS NULL OR @Generation<0 OR @Before IS NULL OR @After IS NULL
           OR DATALENGTH(@Before)<1 OR DATALENGTH(@After)<1
           OR DATALENGTH(@Before)>16777216 OR DATALENGTH(@After)>16777216
           OR (DATALENGTH(@Before)=DATALENGTH(@After) AND @Before=@After)
        BEGIN
            SET @result=9;
            GOTO TransactionEnd;
        END;
        IF @current<>@Generation OR @current=2147483647 OR @inventory IS NULL
           OR DATALENGTH(@inventory)<>DATALENGTH(@Before) OR @inventory<>@Before
        BEGIN
            SET @result=10;
            GOTO TransactionEnd;
        END;
        UPDATE dbo.ChaInfo SET ChaInven=@After
            WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND ChaDeleted=0
                AND DATALENGTH(ChaInven)=DATALENGTH(@Before)
                AND CONVERT(varbinary(max),ChaInven)=@Before;
        IF @@ROWCOUNT<>1 RAISERROR('AccountRewards33: inventory changed during commit.',16,1);
        SET @current=@current+1;
        IF @generationOwner IS NULL
            INSERT dbo.UFAccountRewardCharacter(ChaNum,UserNum,Generation) VALUES(@ChaNum,@UserNum,@current);
        ELSE
        BEGIN
            UPDATE dbo.UFAccountRewardCharacter SET Generation=@current
                WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND Generation=@Generation;
            IF @@ROWCOUNT<>1 RAISERROR('AccountRewards33: generation changed during commit.',16,1);
        END;
        INSERT dbo.UFAccountRewardClaim(UserNum,RewardKey,Operation,ChaNum,Generation,
            BeforeBytes,AfterBytes,BeforeInventory,AfterInventory)
            VALUES(@UserNum,@RewardKey,@Operation,@ChaNum,@current,
                DATALENGTH(@Before),DATALENGTH(@After),@Before,@After);
        SET @mutated=1; SET @result=0;
TransactionEnd:
        IF @mutated=1 AND @result=0 COMMIT TRANSACTION;
        ELSE ROLLBACK TRANSACTION;
    END TRY
    BEGIN CATCH
        DECLARE @error int;
        SET @error=ERROR_NUMBER();
        IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
        SET @current=0;
        SELECT @current=Generation FROM dbo.UFAccountRewardCharacter WHERE ChaNum=@ChaNum AND UserNum=@UserNum;
        SET @result=7;
        IF @error IN(1205,1222) SET @result=6;
        -- Unique constraints are a final fence if a different account races the same GUID.
        IF @error IN(2601,2627)
        BEGIN
            SET @result=9;
            IF EXISTS(SELECT 1 FROM dbo.UFAccountRewardClaim
                WHERE UserNum=@UserNum AND RewardKey=@RewardKey AND Operation=@Operation AND ChaNum=@ChaNum)
            BEGIN
                SELECT @current=Generation FROM dbo.UFAccountRewardClaim
                    WHERE UserNum=@UserNum AND RewardKey=@RewardKey AND Operation=@Operation AND ChaNum=@ChaNum;
                SET @result=0;
            END
            ELSE IF EXISTS(SELECT 1 FROM dbo.UFAccountRewardClaim WHERE UserNum=@UserNum AND RewardKey=@RewardKey)
                SET @result=3;
        END;
    END CATCH;
Finish:
    IF @gotSession=1
        EXEC @lockResult=sys.sp_releaseapplock @Resource=@resource,@LockOwner='Session',@DbPrincipal='public';
    SELECT @result AS Result,@current AS Generation;
END;
GO
