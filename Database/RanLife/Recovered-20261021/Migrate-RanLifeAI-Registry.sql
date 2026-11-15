/*
  Ran Life M2 - persistent AI identity registry
  TARGET: RanGame1 on WIN-C8A5CS0S0C4\RANREFRESH

  IMPORTANT
  - Prepared artifact only. Do not run without explicit owner authorization.
  - Does not create an AI character, copy CharID 189, or modify RanUser.
  - Reserves synthetic positive UserNum values 1500000000..1999999999.
  - Real AI ChaNum values are produced later by ChaInfo IDENTITY/CreateNewCharacter.
*/
USE [RanGame1];
GO

SET NOCOUNT ON;
SET XACT_ABORT ON;

IF NOT EXISTS (SELECT 1 FROM dbo.ChaInfo WITH (NOLOCK) WHERE ChaNum = 189 AND ChaDeleted = 0)
BEGIN
    RAISERROR('Ran Life template CharID 189 is missing or deleted.', 16, 1);
    RETURN;
END;

IF EXISTS (SELECT 1 FROM dbo.ChaInfo WITH (NOLOCK) WHERE UserNum >= 1500000000)
BEGIN
    RAISERROR('Reserved Ran Life UserNum range is already used by ChaInfo.', 16, 1);
    RETURN;
END;

IF EXISTS (SELECT 1 FROM dbo.UserInven WITH (NOLOCK) WHERE UserNum >= 1500000000)
BEGIN
    RAISERROR('Reserved Ran Life UserNum range is already used by UserInven.', 16, 1);
    RETURN;
END;

IF OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NULL
BEGIN
    CREATE TABLE dbo.RanLifeAI
    (
        UserNum             int IDENTITY(1500000000,1) NOT NULL,
        ChaNum              int NULL,
        TemplateChaNum      int NOT NULL,
        AIName              nvarchar(33) NOT NULL,
        LifecycleState      tinyint NOT NULL
            CONSTRAINT DF_RanLifeAI_LifecycleState DEFAULT (0),
        Enabled             bit NOT NULL
            CONSTRAINT DF_RanLifeAI_Enabled DEFAULT (1),
        LeaseFieldServerID  int NULL,
        LeaseToken          uniqueidentifier NULL,
        LeaseUntil          datetime NULL,
        LastSavedAt         datetime NULL,
        LastError           nvarchar(255) NULL,
        CreatedAt           datetime NOT NULL
            CONSTRAINT DF_RanLifeAI_CreatedAt DEFAULT (GETDATE()),
        UpdatedAt           datetime NOT NULL
            CONSTRAINT DF_RanLifeAI_UpdatedAt DEFAULT (GETDATE()),
        RowVersion          rowversion NOT NULL,

        CONSTRAINT PK_RanLifeAI PRIMARY KEY CLUSTERED (UserNum),
        CONSTRAINT UQ_RanLifeAI_AIName UNIQUE NONCLUSTERED (AIName),
        CONSTRAINT CK_RanLifeAI_UserNumRange
            CHECK (UserNum >= 1500000000 AND UserNum <= 1999999999),
        CONSTRAINT CK_RanLifeAI_Template
            CHECK (TemplateChaNum > 0),
        CONSTRAINT CK_RanLifeAI_LifecycleState
            CHECK (LifecycleState BETWEEN 0 AND 4),
        CONSTRAINT CK_RanLifeAI_LeaseShape
            CHECK (
                (LeaseToken IS NULL AND LeaseFieldServerID IS NULL AND LeaseUntil IS NULL)
                OR
                (LeaseToken IS NOT NULL AND LeaseFieldServerID IS NOT NULL AND LeaseUntil IS NOT NULL)
            )
    );

    CREATE UNIQUE NONCLUSTERED INDEX UX_RanLifeAI_ChaNum
        ON dbo.RanLifeAI (ChaNum)
        WHERE ChaNum IS NOT NULL;

    CREATE NONCLUSTERED INDEX IX_RanLifeAI_EnabledLease
        ON dbo.RanLifeAI (Enabled, LifecycleState, LeaseUntil)
        INCLUDE (ChaNum, TemplateChaNum, AIName, LeaseFieldServerID);
END;

/* State values: 0=PROVISIONING, 1=READY, 2=ACTIVE, 3=DISABLED, 4=ERROR.
   Reserve/bind/lease operations are issued by the server as atomic parameterized SQL.
   Keeping the migration to one table prevents a failed preflight from leaving procedures behind. */
GO
