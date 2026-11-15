/*
  DESTRUCTIVE MAINTENANCE MIGRATION FOR RAN LIFE ONLY.

  Reserves UserNum/ChaNum 20000..20499 for 500 RanLife actors.
  This script retires the old RanLife cohort, rebuilds dbo.RanLifeAI with the
  new identity seed, and positions ChaInfo so the next 500 character inserts
  are 20000..20499.  It never copies test CharIDs into another database.

  REQUIRED:
  - Full backups of RanGame1 and RanUser.
  - Session/Login/Agent/Field stopped.
  - Audit-RanLife-Identity20000-ReadOnly.sql reports READY_RESERVED_RANGE_EMPTY.
  - Run once in RanGame1, then install all four M5.2 server executables.
  - Provision all 500 AI before reopening character creation to players.

  Prepared only.  Codex did not execute this script.
*/
USE [RanGame1];
SET NOCOUNT ON;
SET XACT_ABORT ON;

DECLARE @First int = 20000, @Last int = 20499;

IF OBJECT_ID(N'dbo.ChaInfo', N'U') IS NULL OR
   OBJECT_ID(N'dbo.UserInven', N'U') IS NULL OR
   OBJECT_ID(N'dbo.sp_delete_character', N'P') IS NULL
BEGIN
    RAISERROR('Required RanGame1 character objects are missing.', 16, 1);
    RETURN;
END;

IF COLUMNPROPERTY(OBJECT_ID(N'dbo.ChaInfo'), N'ChaNum', 'IsIdentity') <> 1 OR
   CONVERT(bigint, IDENT_INCR(N'dbo.ChaInfo')) <> 1
BEGIN
    RAISERROR('ChaInfo.ChaNum is not the expected IDENTITY(?,1) column.', 16, 1);
    RETURN;
END;

IF OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NULL
BEGIN
    RAISERROR('dbo.RanLifeAI is missing; install the persistence foundation first.', 16, 1);
    RETURN;
END;

IF EXISTS
(
    SELECT 1 FROM dbo.RanLifeAI
    WHERE LeaseToken IS NOT NULL OR LeaseFieldServerID IS NOT NULL OR
          LeaseUntil IS NOT NULL OR LifecycleState = 2
)
BEGIN
    RAISERROR('RanLife actors are active or leased. Stop all four servers first.', 16, 1);
    RETURN;
END;

IF EXISTS (SELECT 1 FROM dbo.ChaInfo
           WHERE ChaNum BETWEEN @First AND @Last OR UserNum BETWEEN @First AND @Last) OR
   EXISTS (SELECT 1 FROM dbo.UserInven WHERE UserNum BETWEEN @First AND @Last) OR
   EXISTS (SELECT 1 FROM RanUser.dbo.UserInfo WHERE UserNum BETWEEN @First AND @Last) OR
   EXISTS (SELECT 1 FROM RanUser.dbo.FullUserInfo WHERE UserNum BETWEEN @First AND @Last)
BEGIN
    RAISERROR('Identity block 20000..20499 is already occupied; no changes were made.', 16, 1);
    RETURN;
END;

IF ISNULL((SELECT MAX(ChaNum) FROM dbo.ChaInfo), 0) >= @First OR
   CONVERT(bigint, IDENT_CURRENT(N'dbo.ChaInfo')) >= @First
BEGIN
    RAISERROR('ChaInfo has already reached the reserved block; no changes were made.', 16, 1);
    RETURN;
END;

IF OBJECT_ID(N'dbo.RanLifeAI_M52_Backup_20261018', N'U') IS NOT NULL OR
   OBJECT_ID(N'dbo.RanLifeChaInfo_M52_Backup_20261018', N'U') IS NOT NULL OR
   OBJECT_ID(N'dbo.RanLifeUserInven_M52_Backup_20261018', N'U') IS NOT NULL
BEGIN
    RAISERROR('M5.2 backup tables already exist; migration was already staged.', 16, 1);
    RETURN;
END;

BEGIN TRY
    BEGIN TRANSACTION;

    SELECT * INTO dbo.RanLifeAI_M52_Backup_20261018
    FROM dbo.RanLifeAI WITH (TABLOCKX, HOLDLOCK);

    SELECT C.* INTO dbo.RanLifeChaInfo_M52_Backup_20261018
    FROM dbo.ChaInfo AS C
    INNER JOIN dbo.RanLifeAI AS R ON R.ChaNum = C.ChaNum AND R.UserNum = C.UserNum;

    SELECT U.* INTO dbo.RanLifeUserInven_M52_Backup_20261018
    FROM dbo.UserInven AS U
    INNER JOIN dbo.RanLifeAI AS R ON R.UserNum = U.UserNum;

    DECLARE @OldChaNum int, @DeleteResult int;
    DECLARE RanLifeDelete CURSOR LOCAL FAST_FORWARD FOR
        SELECT ChaNum FROM dbo.RanLifeAI WHERE ChaNum IS NOT NULL ORDER BY UserNum;

    OPEN RanLifeDelete;
    FETCH NEXT FROM RanLifeDelete INTO @OldChaNum;
    WHILE @@FETCH_STATUS = 0
    BEGIN
        SET @DeleteResult = NULL;
        EXEC dbo.sp_delete_character @OldChaNum, @DeleteResult OUTPUT;
        FETCH NEXT FROM RanLifeDelete INTO @OldChaNum;
    END;
    CLOSE RanLifeDelete;
    DEALLOCATE RanLifeDelete;

    IF EXISTS
    (
        SELECT 1
        FROM dbo.RanLifeAI AS R
        INNER JOIN dbo.ChaInfo AS C ON C.ChaNum = R.ChaNum
        WHERE C.ChaDeleted = 0
    )
    BEGIN
        RAISERROR('At least one old RanLife character was not retired.', 16, 1);
    END;

    DELETE U
    FROM dbo.UserInven AS U
    INNER JOIN dbo.RanLifeAI_M52_Backup_20261018 AS R ON R.UserNum = U.UserNum;

    DROP TABLE dbo.RanLifeAI;

    CREATE TABLE dbo.RanLifeAI
    (
        UserNum             int IDENTITY(20000,1) NOT NULL,
        ChaNum              int NULL,
        TemplateChaNum      int NOT NULL,
        AIName              nvarchar(33) NOT NULL,
        LifecycleState      tinyint NOT NULL CONSTRAINT DF_RanLifeAI_LifecycleState DEFAULT (0),
        Enabled             bit NOT NULL CONSTRAINT DF_RanLifeAI_Enabled DEFAULT (1),
        LeaseFieldServerID  int NULL,
        LeaseToken          uniqueidentifier NULL,
        LeaseUntil          datetime NULL,
        LastSavedAt         datetime NULL,
        LastError           nvarchar(255) NULL,
        CreatedAt           datetime NOT NULL CONSTRAINT DF_RanLifeAI_CreatedAt DEFAULT (GETDATE()),
        UpdatedAt           datetime NOT NULL CONSTRAINT DF_RanLifeAI_UpdatedAt DEFAULT (GETDATE()),
        RowVersion          timestamp NOT NULL,
        CONSTRAINT PK_RanLifeAI PRIMARY KEY CLUSTERED (UserNum),
        CONSTRAINT UQ_RanLifeAI_AIName UNIQUE (AIName),
        CONSTRAINT CK_RanLifeAI_UserNumRange CHECK (UserNum BETWEEN 20000 AND 20499),
        CONSTRAINT CK_RanLifeAI_Template CHECK (TemplateChaNum >= 0),
        CONSTRAINT CK_RanLifeAI_LifecycleState CHECK (LifecycleState BETWEEN 0 AND 4),
        CONSTRAINT CK_RanLifeAI_LeaseShape CHECK
        (
            (LeaseToken IS NULL AND LeaseFieldServerID IS NULL AND LeaseUntil IS NULL) OR
            (LeaseToken IS NOT NULL AND LeaseFieldServerID IS NOT NULL AND LeaseUntil IS NOT NULL)
        )
    );

    CREATE UNIQUE NONCLUSTERED INDEX UX_RanLifeAI_ChaNum
        ON dbo.RanLifeAI (ChaNum) WHERE ChaNum IS NOT NULL;

    CREATE NONCLUSTERED INDEX IX_RanLifeAI_EnabledLease
        ON dbo.RanLifeAI (Enabled, LifecycleState, LeaseUntil)
        INCLUDE (ChaNum, TemplateChaNum, AIName, LeaseFieldServerID);

    DBCC CHECKIDENT (N'dbo.ChaInfo', RESEED, 19999) WITH NO_INFOMSGS;

    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF CURSOR_STATUS('local', 'RanLifeDelete') >= 0 CLOSE RanLifeDelete;
    IF CURSOR_STATUS('local', 'RanLifeDelete') > -3 DEALLOCATE RanLifeDelete;
    IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION;
    DECLARE @Message nvarchar(2048) = ERROR_MESSAGE();
    RAISERROR('%s', 16, 1, @Message);
    RETURN;
END CATCH;

SELECT 'MIGRATION_READY_FOR_PROVISIONING' AS Result,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.ChaInfo')) AS ChaInfoIdentityCurrent,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.RanLifeAI')) AS RanLifeIdentityCurrent,
       (SELECT COUNT(*) FROM dbo.RanLifeAI) AS RegistryRows;

/*
  NEXT, while character creation remains closed to ordinary players:
    1. Install/start the four M5.2 server executables.
    2. Sign in with the GM account.
    3. Run: /ranlife_create_auto 500
    4. Run Verify-RanLife-Identity20000-ReadOnly.sql.
    5. Only after PASS may normal character creation be reopened.
*/
