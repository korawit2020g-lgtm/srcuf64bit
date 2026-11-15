/* SINGLE INSTALL FILE for the existing RanGame1 AI setup.
   Installs Finish recovery V2 and atomic recovery for the exact original43 AI.
   No character/inventory row is changed just by installing.
   Keep servers stopped until both PASS results are returned. */
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1' OR @@TRANCOUNT<>0
BEGIN RAISERROR('Select RanGame1 with no open transaction. Nothing installed.',16,1);RETURN;END;
SET IMPLICIT_TRANSACTIONS OFF;
BEGIN TRY
 EXEC(N'/* Select RanGame1 in SSMS. Run this whole file after the V1 starter migration.
   Changes ONLY sp_FinishRanLifeStarterPotion, with the same six parameters.
   Claim and all existing journal/character/player rows remain unchanged.

   V2 may COMPLETE an existing pending receipt after a route/lease change.
   Field must first prove an EXISTING native 7/3 box or all three native
   unexpired 12-hour potions, open that existing box if needed, and complete
   a synchronous full character save under its current live lease.
   No stock means pending/manual review; NEVER grant another free kit.
   SQL additionally requires current RanLifeAI.LastSavedAt>=original ClaimedAt.
   Original claim revision/lease/field/channel stay unchanged for review.
   State2 replay is idempotent. There is no INSERT, reset or regrant path. */
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF DB_NAME()<>N''RanGame1''
BEGIN RAISERROR(''Select RanGame1. No procedure changed.'',16,1); RETURN; END;
IF @@TRANCOUNT<>0
BEGIN RAISERROR(''Use a connection without an open transaction. Nothing changed.'',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF OBJECT_ID(N''dbo.RanLifeAI'',N''U'') IS NULL OR OBJECT_ID(N''dbo.ChaInfo'',N''U'') IS NULL
 OR OBJECT_ID(N''dbo.RanLifeStarterPotionGrant'',N''U'') IS NULL
 OR OBJECT_ID(N''dbo.sp_FinishRanLifeStarterPotion'',N''P'') IS NULL
BEGIN RAISERROR(''Run the V1 starter potion migration first. Nothing changed.'',16,1); RETURN; END;
IF ISNULL(COL_LENGTH(N''dbo.RanLifeAI'',N''LastSavedAt''),-1)<>8
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeAI'',N''DesiredRevision''),-1)<>8
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeAI'',N''LeaseToken''),-1)<>16
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''UserNum''),-1)<>4
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''ChaNum''),-1)<>4
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''KitVersion''),-1)<>1
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''State''),-1)<>1
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''ClaimedAt''),-1)<>8
 OR ISNULL(COL_LENGTH(N''dbo.RanLifeStarterPotionGrant'',N''CompletedAt''),-1)<>8
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N''dbo.RanLifeAI'')
      AND name=N''LastSavedAt'' AND system_type_id=61)
BEGIN RAISERROR(''Starter journal/save schema requires review. Nothing changed.'',16,1); RETURN; END;
IF NOT EXISTS(SELECT 1 FROM sys.check_constraints
    WHERE parent_object_id=OBJECT_ID(N''dbo.RanLifeStarterPotionGrant'')
     AND name=N''CK_RanLifeStarterPotionGrant_V1'' AND is_disabled=0 AND is_not_trusted=0)
BEGIN RAISERROR(''Trusted V1 starter journal constraint is required. Nothing changed.'',16,1); RETURN; END;

IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N''dbo.sp_FinishRanLifeStarterPotion''))<>6
 OR EXISTS(SELECT 1 FROM sys.parameters AS P
      WHERE P.object_id=OBJECT_ID(N''dbo.sp_FinishRanLifeStarterPotion'') AND
       (P.parameter_id NOT BETWEEN 1 AND 6
        OR P.name<>CASE P.parameter_id WHEN 1 THEN N''@UserNum'' WHEN 2 THEN N''@ChaNum''
             WHEN 3 THEN N''@FieldServerID'' WHEN 4 THEN N''@Channel''
             WHEN 5 THEN N''@LeaseToken'' WHEN 6 THEN N''@Result'' END
        OR P.system_type_id<>CASE WHEN P.parameter_id=5 THEN 36 ELSE 56 END
        OR P.user_type_id<>P.system_type_id
        OR P.max_length<>CASE WHEN P.parameter_id=5 THEN 16 ELSE 4 END
        OR P.is_output<>CASE WHEN P.parameter_id=6 THEN 1 ELSE 0 END))
BEGIN RAISERROR(''Finish procedure signature differs from V1. Nothing changed.'',16,1); RETURN; END;

DECLARE @Definition nvarchar(max);
SET @Definition=OBJECT_DEFINITION(OBJECT_ID(N''dbo.sp_FinishRanLifeStarterPotion''));
IF @Definition IS NULL OR @Definition NOT LIKE N''%RanLifeStarterPotionJournal_v1%''
BEGIN RAISERROR(''Only the known V1 finish procedure may be upgraded. Nothing changed.'',16,1); RETURN; END;
IF @Definition LIKE N''%RanLifeStarterPotionFinishRecovery_v2%''
BEGIN SELECT N''PASS_STARTER_POTION_FINISH_RECOVERY_V2_ALREADY_PRESENT'' AS MigrationResult; RETURN; END;
IF @Definition NOT LIKE N''%DesiredRevision=@Revision AND LeaseToken=@LeaseToken%''
 OR @Definition NOT LIKE N''%UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE()%''
BEGIN RAISERROR(''Existing V1 finish body differs; review it before upgrading. Nothing changed.'',16,1); RETURN; END;

BEGIN TRY
 BEGIN TRANSACTION;
 EXEC(N''ALTER PROCEDURE dbo.sp_FinishRanLifeStarterPotion
  @UserNum int,@ChaNum int,@FieldServerID int,@Channel int,
  @LeaseToken uniqueidentifier,@Result int OUTPUT
 AS
 BEGIN
  /* RanLifeStarterPotionJournal_v1 compatibility.
     RanLifeStarterPotionFinishRecovery_v2: complete existing stock only;
     native stock proof plus synchronous Save must precede this call. */
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0) NOT BETWEEN 20050 AND 20499
   OR ISNULL(@ChaNum,0)<>@UserNum OR ISNULL(@FieldServerID,-1)<0
   OR ISNULL(@Channel,-1)<0 OR @LeaseToken IS NULL
   OR @LeaseToken=CONVERT(uniqueidentifier,''''00000000-0000-0000-0000-000000000000'''') RETURN;
  SET IMPLICIT_TRANSACTIONS OFF;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Owned bit,@SavedAt datetime,@ClaimedAt datetime,@State tinyint;
   SET @Owned=0;
   SELECT @Owned=1,@SavedAt=R.LastSavedAt
    FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK,ROWLOCK)
    WHERE R.UserNum=@UserNum AND R.ChaNum=@ChaNum AND R.Enabled=1 AND R.LifecycleState=2
     AND R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0
     AND R.DesiredFieldServerID=@FieldServerID AND R.DesiredChannel=@Channel
     AND R.LeaseFieldServerID=@FieldServerID AND R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE()
     AND EXISTS(SELECT 1 FROM dbo.ChaInfo AS C
       WHERE C.ChaNum=@ChaNum AND C.UserNum=@UserNum AND C.ChaDeleted=0);
   IF @Owned<>1 BEGIN ROLLBACK TRANSACTION; RETURN; END;
   SELECT @State=State,@ClaimedAt=ClaimedAt
    FROM dbo.RanLifeStarterPotionGrant WITH(UPDLOCK,HOLDLOCK,ROWLOCK)
    WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND KitVersion=1;
   IF @State=2 BEGIN COMMIT TRANSACTION; SET @Result=1; RETURN; END;
   IF ISNULL(@State,0)<>1 OR @SavedAt IS NULL OR @ClaimedAt IS NULL OR @SavedAt<@ClaimedAt
    BEGIN ROLLBACK TRANSACTION; RETURN; END;
   /* Claim ownership history is immutable. Only mark the already-owned,
      already-saved kit completed; this never authorizes a new native item. */
   UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE()
    WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND KitVersion=1 AND State=1 AND ClaimedAt=@ClaimedAt;
   IF @@ROWCOUNT<>1 BEGIN ROLLBACK TRANSACTION; RETURN; END;
   COMMIT TRANSACTION;
   SET @Result=1;
  END TRY
  BEGIN CATCH
   IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
   SET @Result=-1;
  END CATCH;
 END;'');
 COMMIT TRANSACTION;
 SELECT N''PASS_STARTER_POTION_FINISH_RECOVERY_V2'' AS MigrationResult;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @Message nvarchar(2048);
 SET @Message=ERROR_MESSAGE();
 RAISERROR(@Message,16,1);
 RETURN;
END CATCH;
');
 EXEC(N'/* RanGame1 only. Install while servers are stopped. No player inventory is changed
   by running this migration. The native server may recover only the exact 43
   original pending AI claims supplied by the operator, after proving real
   inventory. Inventory replacement, recovery audit and receipt State2 are one
   transaction; committed receipts never authorize another recovery.
   Keep BeforeImage/AfterImage for review; these are AI inventory backups only.
   No reset/delete of the original grant history. */
SET NOCOUNT ON; SET XACT_ABORT ON;
IF DB_NAME()<>N''RanGame1'' OR @@TRANCOUNT<>0
BEGIN RAISERROR(''Select RanGame1 in a connection without an open transaction.'',16,1); RETURN; END;
IF OBJECT_ID(N''dbo.RanLifeAI'',N''U'') IS NULL OR OBJECT_ID(N''dbo.ChaInfo'',N''U'') IS NULL
 OR OBJECT_ID(N''dbo.RanLifeStarterPotionGrant'',N''U'') IS NULL
BEGIN RAISERROR(''Existing starter potion schema is required.'',16,1); RETURN; END;
IF COL_LENGTH(N''dbo.ChaInfo'',N''ChaInven'') IS NULL OR COL_LENGTH(N''dbo.RanLifeAI'',N''LastSavedAt'') IS NULL
BEGIN RAISERROR(''Native inventory/save columns are required.'',16,1); RETURN; END;
IF OBJECT_ID(N''dbo.RanLifePotionRecoveryAudit'') IS NOT NULL
 AND OBJECT_ID(N''dbo.RanLifePotionRecoveryAudit'',N''U'') IS NULL
BEGIN RAISERROR(''Recovery audit name is already used.'',16,1); RETURN; END;
IF OBJECT_ID(N''dbo.RanLifePotionRecoveryAudit'',N''U'') IS NOT NULL
 AND (COL_LENGTH(N''dbo.RanLifePotionRecoveryAudit'',N''BeforeImage'') IS NULL
      OR COL_LENGTH(N''dbo.RanLifePotionRecoveryAudit'',N''AfterImage'') IS NULL
      OR COL_LENGTH(N''dbo.RanLifePotionRecoveryAudit'',N''OriginalClaimedAt'')<>8)
BEGIN RAISERROR(''Existing recovery audit requires review.'',16,1); RETURN; END;
IF OBJECT_ID(N''dbo.sp_RepairRanLifePotionInventory'') IS NOT NULL
 AND ISNULL(OBJECT_DEFINITION(OBJECT_ID(N''dbo.sp_RepairRanLifePotionInventory'')),N'''') NOT LIKE N''%RanLifePotionRecovery43_v1%''
BEGIN RAISERROR(''Existing recovery procedure requires review.'',16,1); RETURN; END;
BEGIN TRY
 BEGIN TRANSACTION;
 IF OBJECT_ID(N''dbo.RanLifePotionRecoveryAudit'',N''U'') IS NULL
 CREATE TABLE dbo.RanLifePotionRecoveryAudit
 (
  UserNum int NOT NULL PRIMARY KEY,ChaNum int NOT NULL,OriginalClaimedAt datetime NOT NULL,
  CaseCode tinyint NOT NULL,AddedMask tinyint NOT NULL,ConsumedBox bit NOT NULL,
  BeforeImage varbinary(max) NOT NULL,AfterImage varbinary(max) NOT NULL,RecoveredAt datetime NOT NULL,
  CONSTRAINT CK_RanLifePotionRecoveryAudit CHECK
   (UserNum BETWEEN 20050 AND 20499 AND ChaNum=UserNum AND CaseCode BETWEEN 1 AND 4
    AND AddedMask BETWEEN 1 AND 7 AND RecoveredAt>=OriginalClaimedAt)
 );
 IF OBJECT_ID(N''dbo.sp_RepairRanLifePotionInventory'',N''P'') IS NULL
 EXEC(N''CREATE PROCEDURE dbo.sp_RepairRanLifePotionInventory
 @UserNum int,@ChaNum int,@FieldServerID int,@Channel int,@LeaseToken uniqueidentifier,
 @Before varbinary(max),@After varbinary(max),@MissingMask int,@CaseCode int,@ConsumedBox bit,@Result int OUTPUT
AS BEGIN
 /* RanLifePotionRecovery43_v1: native serialized inventory and receipt commit together.
    Native caller preserves real potions, consumes an existing exact kit box,
    and supplies only the missing types. No world-drop path is used. */
 SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
 SET LOCK_TIMEOUT 10000;
 IF @@TRANCOUNT<>0 OR @UserNum NOT BETWEEN 20050 AND 20499 OR @ChaNum<>@UserNum
  OR ISNULL(@FieldServerID,-1)<0 OR ISNULL(@Channel,-1)<0 OR @LeaseToken IS NULL
  OR @LeaseToken=CONVERT(uniqueidentifier,''''00000000-0000-0000-0000-000000000000'''')
  OR ISNULL(DATALENGTH(@Before),0) NOT BETWEEN 1 AND 2097152
  OR ISNULL(DATALENGTH(@After),0) NOT BETWEEN 1 AND 2097152 OR @Before=@After
  OR ISNULL(@MissingMask,0) NOT BETWEEN 1 AND 7 OR ISNULL(@CaseCode,0) NOT BETWEEN 1 AND 4
  OR @ConsumedBox IS NULL RETURN;
 SET IMPLICIT_TRANSACTIONS OFF;
 DECLARE @Approved TABLE(UserNum int PRIMARY KEY,ClaimedAt datetime NOT NULL);
 INSERT INTO @Approved VALUES
   (20056,CONVERT(datetime,''''2026-10-25 16:36:42.940'''',121)),
   (20057,CONVERT(datetime,''''2026-10-25 16:34:48.400'''',121)),
   (20058,CONVERT(datetime,''''2026-10-25 16:07:28.260'''',121)),
   (20059,CONVERT(datetime,''''2026-10-25 16:35:51.747'''',121)),
   (20063,CONVERT(datetime,''''2026-10-25 16:35:59.560'''',121)),
   (20065,CONVERT(datetime,''''2026-10-25 16:35:20.917'''',121)),
   (20072,CONVERT(datetime,''''2026-10-25 16:35:32.427'''',121)),
   (20073,CONVERT(datetime,''''2026-10-25 16:36:49.653'''',121)),
   (20074,CONVERT(datetime,''''2026-10-25 16:37:06.683'''',121)),
   (20075,CONVERT(datetime,''''2026-10-25 16:35:59.700'''',121)),
   (20076,CONVERT(datetime,''''2026-10-25 16:35:54.430'''',121)),
   (20077,CONVERT(datetime,''''2026-10-25 16:36:18.867'''',121)),
   (20078,CONVERT(datetime,''''2026-10-25 16:36:21.817'''',121)),
   (20079,CONVERT(datetime,''''2026-10-25 16:36:43.213'''',121)),
   (20083,CONVERT(datetime,''''2026-10-25 16:37:10.273'''',121)),
   (20088,CONVERT(datetime,''''2026-10-25 16:35:16.357'''',121)),
   (20097,CONVERT(datetime,''''2026-10-25 16:36:49.817'''',121)),
   (20098,CONVERT(datetime,''''2026-10-25 16:36:18.883'''',121)),
   (20099,CONVERT(datetime,''''2026-10-25 16:35:49.267'''',121)),
   (20103,CONVERT(datetime,''''2026-10-25 16:36:40.180'''',121)),
   (20104,CONVERT(datetime,''''2026-10-25 16:34:54.580'''',121)),
   (20106,CONVERT(datetime,''''2026-10-25 16:34:56.740'''',121)),
   (20143,CONVERT(datetime,''''2026-10-25 16:36:05.230'''',121)),
   (20144,CONVERT(datetime,''''2026-10-25 16:37:03.780'''',121)),
   (20145,CONVERT(datetime,''''2026-10-25 16:35:39.857'''',121)),
   (20146,CONVERT(datetime,''''2026-10-25 16:34:29.517'''',121)),
   (20147,CONVERT(datetime,''''2026-10-25 16:35:44.493'''',121)),
   (20148,CONVERT(datetime,''''2026-10-25 16:35:12.203'''',121)),
   (20149,CONVERT(datetime,''''2026-10-25 16:36:10.757'''',121)),
   (20150,CONVERT(datetime,''''2026-10-25 16:35:54.653'''',121)),
   (20151,CONVERT(datetime,''''2026-10-25 16:34:52.613'''',121)),
   (20153,CONVERT(datetime,''''2026-10-25 16:36:46.927'''',121)),
   (20154,CONVERT(datetime,''''2026-10-25 16:36:28.177'''',121)),
   (20163,CONVERT(datetime,''''2026-10-25 16:37:10.903'''',121)),
   (20174,CONVERT(datetime,''''2026-10-25 16:36:40.693'''',121)),
   (20178,CONVERT(datetime,''''2026-10-25 16:36:10.850'''',121)),
   (20189,CONVERT(datetime,''''2026-10-25 16:22:22.713'''',121)),
   (20192,CONVERT(datetime,''''2026-10-25 16:37:04.147'''',121)),
   (20195,CONVERT(datetime,''''2026-10-25 16:36:34.623'''',121)),
   (20198,CONVERT(datetime,''''2026-10-25 16:35:40.087'''',121)),
   (20201,CONVERT(datetime,''''2026-10-25 16:36:08.233'''',121)),
   (20204,CONVERT(datetime,''''2026-10-25 16:35:54.897'''',121)),
   (20232,CONVERT(datetime,''''2026-10-25 16:21:05.457'''',121));
 BEGIN TRY
  BEGIN TRANSACTION;
  DECLARE @Owned bit,@ClaimedAt datetime,@State tinyint;
  SET @Owned=0;
  SELECT @Owned=1 FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK)
   WHERE R.UserNum=@UserNum AND R.ChaNum=@ChaNum AND R.Enabled=1 AND R.LifecycleState=2
    AND R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0
    AND R.DesiredFieldServerID=@FieldServerID AND R.DesiredChannel=@Channel
    AND R.LeaseFieldServerID=@FieldServerID AND R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE();
  IF @Owned<>1 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  SELECT @State=J.State,@ClaimedAt=J.ClaimedAt FROM dbo.RanLifeStarterPotionGrant AS J WITH(UPDLOCK,HOLDLOCK)
   INNER JOIN @Approved AS A ON A.UserNum=J.UserNum AND A.ClaimedAt=J.ClaimedAt
   WHERE J.UserNum=@UserNum AND J.ChaNum=@ChaNum AND J.KitVersion=1;
  IF @State=2 BEGIN COMMIT; SET @Result=2; RETURN; END;
  IF ISNULL(@State,0)<>1 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  IF EXISTS(SELECT 1 FROM dbo.RanLifePotionRecoveryAudit WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum)
   BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  UPDATE dbo.ChaInfo SET ChaInven=@After
   WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND ChaDeleted=0
    AND DATALENGTH(ChaInven)=DATALENGTH(@Before) AND CONVERT(varbinary(max),ChaInven)=@Before;
  IF @@ROWCOUNT<>1 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  INSERT INTO dbo.RanLifePotionRecoveryAudit
   (UserNum,ChaNum,OriginalClaimedAt,CaseCode,AddedMask,ConsumedBox,BeforeImage,AfterImage,RecoveredAt)
   VALUES(@UserNum,@ChaNum,@ClaimedAt,@CaseCode,@MissingMask,@ConsumedBox,@Before,@After,GETDATE());
  UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE()
   WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND KitVersion=1 AND State=1 AND ClaimedAt=@ClaimedAt;
  IF @@ROWCOUNT<>1 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  UPDATE dbo.RanLifeAI SET LastSavedAt=GETDATE(),UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND LeaseToken=@LeaseToken AND LeaseFieldServerID=@FieldServerID;
  IF @@ROWCOUNT<>1 BEGIN ROLLBACK; SET @Result=0; RETURN; END;
  COMMIT; SET @Result=1;
 END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; SET @Result=-1; END CATCH;
END;'');
 COMMIT;
 SELECT N''PASS_RANLIFE_POTION_RECOVERY43_V1'' AS MigrationResult;
END TRY BEGIN CATCH IF @@TRANCOUNT>0 ROLLBACK; DECLARE @Error nvarchar(2048);SET @Error=ERROR_MESSAGE();RAISERROR(@Error,16,1);RETURN; END CATCH;
-- Read-only: no inventory blobs or ownership tokens in operator output.
SELECT A.UserNum,R.AIName,A.OriginalClaimedAt,A.RecoveredAt,A.AddedMask,A.ConsumedBox,
 CASE A.CaseCode WHEN 1 THEN N''MISSING_KIT_RESTORED'' WHEN 2 THEN N''EXISTING_BOX_OPENED''
 WHEN 3 THEN N''PARTIAL_KIT_COMPLETED'' WHEN 4 THEN N''INVALID_TIMED_ITEMS_REPLACED'' END AS RecoveryResult
FROM dbo.RanLifePotionRecoveryAudit AS A
LEFT JOIN dbo.RanLifeAI AS R ON R.UserNum=A.UserNum AND R.ChaNum=A.ChaNum ORDER BY A.UserNum;

');
 SELECT N'PASS_AI_COMPLETE_INSTALL_20261025' AS InstallResult;
END TRY BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK;
 DECLARE @Message nvarchar(2048);SET @Message=ERROR_MESSAGE();
 RAISERROR(@Message,16,1);RETURN;
END CATCH;

