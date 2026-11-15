/* Fresh RanLife registry installation for the current 20000..20499 runtime.
   Run in RanGame1 with Agent/Fields stopped after taking a database backup.
   No character template is required. TemplateChaNum=0 selects automatic profiles.
   Includes the M5.10 desired role/map columns and constraint.
   Creates registry schema only: no actor/account/inventory rows are created,
   deleted or adopted; no existing identity is reseeded. Provisioning is separate.
   An existing registry must use its appropriate migration, not this installer.
   Prepared artifact only; not executed against the user's SQL Server.
*/
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF @@TRANCOUNT<>0
BEGIN
    RAISERROR('Run the installer outside an existing transaction.',16,1);
    RETURN;
END;
IF DB_NAME()<>N'RanGame1'
BEGIN
    RAISERROR('Select RanGame1 before running the installer.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
   OR OBJECT_ID(N'dbo.UserInven',N'U') IS NULL
BEGIN
    RAISERROR('Required game tables ChaInfo/UserInven are missing.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.RanLifeAI') IS NOT NULL
BEGIN
    RAISERROR('RanLifeAI already exists. No changes made; use the matching migration.',16,1);
    RETURN;
END;

BEGIN TRY
    BEGIN TRAN;
    /* Compile the new schema separately from the preflight checks. */
    EXEC(N'CREATE TABLE dbo.RanLifeAI
    (
        UserNum int IDENTITY(20000,1) NOT NULL,
        ChaNum int NULL,
        TemplateChaNum int NOT NULL,
        AIName nvarchar(33) NOT NULL,
        LifecycleState tinyint NOT NULL CONSTRAINT DF_RanLifeAI_LifecycleState DEFAULT(0),
        Enabled bit NOT NULL CONSTRAINT DF_RanLifeAI_Enabled DEFAULT(1),
        LeaseFieldServerID int NULL,
        LeaseToken uniqueidentifier NULL,
        LeaseUntil datetime NULL,
        LastSavedAt datetime NULL,
        LastError nvarchar(255) NULL,
        CreatedAt datetime NOT NULL CONSTRAINT DF_RanLifeAI_CreatedAt DEFAULT(GETDATE()),
        UpdatedAt datetime NOT NULL CONSTRAINT DF_RanLifeAI_UpdatedAt DEFAULT(GETDATE()),
        RowVersion rowversion NOT NULL,
        DesiredMode tinyint NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMode DEFAULT(0),
        DesiredActive bit NOT NULL CONSTRAINT DF_RanLifeAI_DesiredActive DEFAULT(0),
        DesiredFieldServerID int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredFieldServerID DEFAULT(0),
        DesiredChannel int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredChannel DEFAULT(0),
        DesiredMapMain int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMapMain DEFAULT(0),
        DesiredMapSub int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredMapSub DEFAULT(0),
        DesiredRadius int NOT NULL CONSTRAINT DF_RanLifeAI_DesiredRadius DEFAULT(0),
        DesiredRevision bigint NOT NULL CONSTRAINT DF_RanLifeAI_DesiredRevision DEFAULT(0),
        DesiredUpdatedAt datetime NULL CONSTRAINT DF_RanLifeAI_DesiredUpdatedAt DEFAULT(GETDATE()),
        CONSTRAINT PK_RanLifeAI PRIMARY KEY CLUSTERED(UserNum),
        CONSTRAINT UQ_RanLifeAI_AIName UNIQUE NONCLUSTERED(AIName),
        CONSTRAINT CK_RanLifeAI_UserNumRange CHECK(UserNum BETWEEN 20000 AND 20499),
        CONSTRAINT CK_RanLifeAI_Template CHECK(TemplateChaNum>=0),
        CONSTRAINT CK_RanLifeAI_LifecycleState CHECK(LifecycleState BETWEEN 0 AND 4),
        CONSTRAINT CK_RanLifeAI_LeaseShape CHECK
        ((LeaseToken IS NULL AND LeaseFieldServerID IS NULL AND LeaseUntil IS NULL)
         OR (LeaseToken IS NOT NULL AND LeaseFieldServerID IS NOT NULL AND LeaseUntil IS NOT NULL)),
        CONSTRAINT CK_RanLifeAI_DesiredState CHECK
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
               AND DesiredMapMain=22 AND DesiredMapSub=0 AND DesiredRadius=0)))
    );
    CREATE UNIQUE NONCLUSTERED INDEX UX_RanLifeAI_ChaNum
        ON dbo.RanLifeAI(ChaNum) WHERE ChaNum IS NOT NULL;
    CREATE NONCLUSTERED INDEX IX_RanLifeAI_EnabledLease
        ON dbo.RanLifeAI(Enabled,LifecycleState,LeaseUntil)
        INCLUDE(ChaNum,TemplateChaNum,AIName,LeaseFieldServerID);');
    COMMIT;
    SELECT N'PASS_CURRENT_RANLIFE_SCHEMA_CREATED' AS InstallResult,
           DB_NAME() AS DatabaseName,
           OBJECT_ID(N'dbo.RanLifeAI',N'U') AS RegistryObjectID;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT>0 ROLLBACK;
    DECLARE @Error nvarchar(2048);
    SET @Error=ERROR_MESSAGE();
    RAISERROR('%s',16,1,@Error);
END CATCH;
