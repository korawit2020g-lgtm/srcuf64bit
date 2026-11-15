/* RanLife M5.10 durable role/map intent. Prepared artifact: run manually.
   Select the correct game database first (normally RanGame1).
   Stop Agent + every Field first; take a database backup. No live migration.
   Existing identities remain INACTIVE. Configure groups once via GM commands;
   subsequent restarts restore those assignments automatically.
   No lease is cleared, and no character/account/inventory/identity is changed.
   SQL Server 2008-compatible. Re-running a completed migration is safe. */
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF DB_NAME() IN (N'master',N'model',N'msdb',N'tempdb')
BEGIN
    RAISERROR('Select the game database before running this migration.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'UserNum') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'ChaNum') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'Enabled') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'LifecycleState') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'LeaseUntil') IS NULL
   OR COL_LENGTH(N'dbo.RanLifeAI',N'LeaseToken') IS NULL
BEGIN
    RAISERROR('The complete existing RanLifeAI registry is required.',16,1);
    RETURN;
END;

DECLARE @Existing int;
SELECT @Existing=COUNT(*) FROM sys.columns
WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND name IN
 (N'DesiredMode',N'DesiredActive',N'DesiredFieldServerID',N'DesiredChannel',
  N'DesiredMapMain',N'DesiredMapSub',N'DesiredRadius',N'DesiredRevision',N'DesiredUpdatedAt');
IF @Existing NOT IN (0,9)
BEGIN
    RAISERROR('Partial desired-state schema found; no changes made. Review before repairing.',16,1);
    RETURN;
END;
IF @Existing=9 AND
 (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND
  ((name=N'DesiredMode' AND system_type_id=48 AND is_nullable=0) OR
   (name=N'DesiredActive' AND system_type_id=104 AND is_nullable=0) OR
   (name IN(N'DesiredFieldServerID',N'DesiredChannel',N'DesiredMapMain',N'DesiredMapSub',N'DesiredRadius')
     AND system_type_id=56 AND is_nullable=0) OR
   (name=N'DesiredRevision' AND system_type_id=127 AND is_nullable=0) OR
   (name=N'DesiredUpdatedAt' AND system_type_id=61)))<>9
BEGIN
    RAISERROR('Existing desired-state column types/nullability do not match M5.10.',16,1);
    RETURN;
END;

BEGIN TRY
    BEGIN TRAN;
    IF EXISTS(SELECT 1 FROM dbo.RanLifeAI WITH(UPDLOCK,HOLDLOCK)
              WHERE LeaseToken IS NOT NULL AND LeaseUntil>=GETDATE())
        RAISERROR('Active RanLife lease found. Stop Agent/Fields and wait for lease expiry.',16,1);

    IF @Existing=0
        EXEC(N'ALTER TABLE dbo.RanLifeAI ADD
          DesiredMode tinyint NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMode DEFAULT(0) WITH VALUES,
          DesiredActive bit NOT NULL CONSTRAINT DF_RanLifeAI_DesiredActive DEFAULT(0) WITH VALUES,
          DesiredFieldServerID int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredFieldServerID DEFAULT(0) WITH VALUES,
          DesiredChannel int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredChannel DEFAULT(0) WITH VALUES,
          DesiredMapMain int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMapMain DEFAULT(0) WITH VALUES,
          DesiredMapSub int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMapSub DEFAULT(0) WITH VALUES,
          DesiredRadius int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredRadius DEFAULT(0) WITH VALUES,
          DesiredRevision bigint NOT NULL CONSTRAINT DF_RanLifeAI_DesiredRevision DEFAULT(0) WITH VALUES,
          DesiredUpdatedAt datetime NULL CONSTRAINT DF_RanLifeAI_DesiredUpdatedAt DEFAULT(GETDATE()) WITH VALUES;');

    /* Dynamic SQL is required: SQL Server compiles a batch before ADD columns. */
    IF NOT EXISTS(SELECT 1 FROM sys.check_constraints
                  WHERE parent_object_id=OBJECT_ID(N'dbo.RanLifeAI')
                    AND name=N'CK_RanLifeAI_DesiredState')
        EXEC(N'ALTER TABLE dbo.RanLifeAI WITH CHECK ADD CONSTRAINT CK_RanLifeAI_DesiredState CHECK
        (DesiredRevision>=0 AND DesiredMode BETWEEN 0 AND 3
         AND DesiredFieldServerID BETWEEN 0 AND 9 AND DesiredChannel BETWEEN 0 AND 9
         AND DesiredMapMain BETWEEN 0 AND 65534 AND DesiredMapSub BETWEEN 0 AND 65534
         AND ((DesiredMode=0 AND DesiredActive=0 AND DesiredFieldServerID=0 AND DesiredChannel=0
               AND DesiredMapMain=0 AND DesiredMapSub=0 AND DesiredRadius=0)
          OR (DesiredMode=1 AND UserNum BETWEEN 20050 AND 20499 AND ChaNum IS NOT NULL AND ChaNum=UserNum
               AND DesiredRadius BETWEEN 50 AND 300)
          OR (DesiredMode=2 AND UserNum BETWEEN 20000 AND 20024 AND ChaNum IS NOT NULL AND ChaNum=UserNum
               AND DesiredMapMain=22 AND DesiredMapSub=0 AND DesiredRadius=0)
          OR (DesiredMode=3 AND UserNum BETWEEN 20025 AND 20049 AND ChaNum IS NOT NULL AND ChaNum=UserNum
               AND DesiredMapMain=22 AND DesiredMapSub=0 AND DesiredRadius=0)));');
    EXEC(N'ALTER TABLE dbo.RanLifeAI WITH CHECK CHECK CONSTRAINT CK_RanLifeAI_DesiredState;');
    COMMIT;
    SELECT N'PASS_DESIRED_STATE_SCHEMA_EXISTING_GROUPS_NOT_AUTO_ENABLED' AS MigrationResult;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT>0 ROLLBACK;
    DECLARE @Error nvarchar(2048);
    SET @Error=ERROR_MESSAGE();
    RAISERROR(@Error,16,1);
END CATCH;
