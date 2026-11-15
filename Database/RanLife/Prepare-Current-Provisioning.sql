/* Second step after Install-Current-Registry.sql, for a fresh empty registry.
   Back up RanGame1/RanUser. Stop Session/Login/Agent/Field and all account or
   character creation before running in RanGame1. Keep player creation closed
   until /ranlife_create_auto 500 has finished with all 500 actors bound.
   Advances ChaInfo identity to 19999 ONLY when the reserved block is unused
   and the character sequence has not reached 20000. No rows are changed/deleted.
   No character template is required. No SQL was executed by Codex.
*/
SET NOCOUNT ON;
SET XACT_ABORT ON;

/* Withdrawn for the user's existing /ranlife_hunt deployment. */
RAISERROR('WITHDRAWN: do not reprovision or reseed existing AI. Follow the current SQL run-order guide.',16,1);
RETURN;

IF @@TRANCOUNT<>0
BEGIN
    RAISERROR('Run this preparation outside an existing transaction.',16,1);
    RETURN;
END;
IF DB_NAME()<>N'RanGame1'
BEGIN
    RAISERROR('Select RanGame1 before running preparation.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL
   OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
   OR OBJECT_ID(N'dbo.UserInven',N'U') IS NULL
   OR OBJECT_ID(N'RanUser.dbo.UserInfo',N'U') IS NULL
   OR OBJECT_ID(N'RanUser.dbo.FullUserInfo',N'U') IS NULL
BEGIN
    RAISERROR('Required game/account tables are missing or inaccessible. Install the registry first.',16,1);
    RETURN;
END;

BEGIN TRY
    BEGIN TRAN;
    DECLARE @Rows bigint, @CharacterRows bigint, @Current bigint, @Maximum bigint;
    SELECT @Rows=COUNT_BIG(*) FROM dbo.RanLifeAI WITH(TABLOCKX,HOLDLOCK);
    IF @Rows<>0
        RAISERROR('Registry already contains actors. Fresh population preparation refused.',16,1);
    IF COLUMNPROPERTY(OBJECT_ID(N'dbo.RanLifeAI'),N'UserNum','IsIdentity')<>1
       OR CONVERT(bigint,IDENT_SEED(N'dbo.RanLifeAI'))<>20000
       OR CONVERT(bigint,IDENT_INCR(N'dbo.RanLifeAI'))<>1
       OR EXISTS(SELECT 1 FROM sys.identity_columns
                 WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND last_value IS NOT NULL)
        RAISERROR('Registry must be a fresh unused IDENTITY(20000,1). No identity was changed.',16,1);

    SELECT @CharacterRows=COUNT_BIG(*),@Maximum=MAX(CONVERT(bigint,ChaNum))
    FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK);
    SELECT @Rows=COUNT_BIG(*) FROM dbo.UserInven WITH(TABLOCKX,HOLDLOCK);
    SELECT @Rows=COUNT_BIG(*) FROM RanUser.dbo.UserInfo WITH(TABLOCKX,HOLDLOCK);
    SELECT @Rows=COUNT_BIG(*) FROM RanUser.dbo.FullUserInfo WITH(TABLOCKX,HOLDLOCK);

    IF @CharacterRows=0
        RAISERROR('ChaInfo is empty. First-insert identity behavior needs separate preparation; no changes made.',16,1);
    IF COLUMNPROPERTY(OBJECT_ID(N'dbo.ChaInfo'),N'ChaNum','IsIdentity')<>1
       OR CONVERT(bigint,IDENT_INCR(N'dbo.ChaInfo'))<>1
        RAISERROR('ChaInfo.ChaNum must be an IDENTITY column with increment 1.',16,1);
    SET @Current=CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'));
    IF @Current IS NULL OR @Current>=20000 OR @Maximum>=20000
        RAISERROR('ChaInfo sequence has reached the reserved range or cannot be read. No changes made.',16,1);

    IF EXISTS(SELECT 1 FROM dbo.ChaInfo
              WHERE ChaNum BETWEEN 20000 AND 20499 OR UserNum BETWEEN 20000 AND 20499)
       OR EXISTS(SELECT 1 FROM dbo.UserInven WHERE UserNum BETWEEN 20000 AND 20499)
       OR EXISTS(SELECT 1 FROM RanUser.dbo.UserInfo WHERE UserNum BETWEEN 20000 AND 20499)
       OR EXISTS(SELECT 1 FROM RanUser.dbo.FullUserInfo WHERE UserNum BETWEEN 20000 AND 20499)
        RAISERROR('Reserved IDs 20000..20499 are occupied. No changes made.',16,1);

    IF @Current<19999
        DBCC CHECKIDENT(N'dbo.ChaInfo',RESEED,19999) WITH NO_INFOMSGS;
    IF CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'))<>19999
        RAISERROR('Character identity preparation failed.',16,1);
    COMMIT;
    SELECT N'READY_FOR_RANLIFE_CREATE_AUTO_500' AS PreparationResult,
           CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo')) AS ChaInfoIdentityCurrent;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT>0 ROLLBACK;
    DECLARE @Error nvarchar(2048);
    SET @Error=ERROR_MESSAGE();
    RAISERROR('%s',16,1,@Error);
END CATCH;
