/* Select RanGame1 in SSMS. Run this whole file after the V1 starter migration.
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
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1. No procedure changed.',16,1); RETURN; END;
IF @@TRANCOUNT<>0
BEGIN RAISERROR('Use a connection without an open transaction. Nothing changed.',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
 OR OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NULL
 OR OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion',N'P') IS NULL
BEGIN RAISERROR('Run the V1 starter potion migration first. Nothing changed.',16,1); RETURN; END;
IF ISNULL(COL_LENGTH(N'dbo.RanLifeAI',N'LastSavedAt'),-1)<>8
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeAI',N'DesiredRevision'),-1)<>8
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeAI',N'LeaseToken'),-1)<>16
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'UserNum'),-1)<>4
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'ChaNum'),-1)<>4
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'KitVersion'),-1)<>1
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'State'),-1)<>1
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'ClaimedAt'),-1)<>8
 OR ISNULL(COL_LENGTH(N'dbo.RanLifeStarterPotionGrant',N'CompletedAt'),-1)<>8
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI')
      AND name=N'LastSavedAt' AND system_type_id=61)
BEGIN RAISERROR('Starter journal/save schema requires review. Nothing changed.',16,1); RETURN; END;
IF NOT EXISTS(SELECT 1 FROM sys.check_constraints
    WHERE parent_object_id=OBJECT_ID(N'dbo.RanLifeStarterPotionGrant')
     AND name=N'CK_RanLifeStarterPotionGrant_V1' AND is_disabled=0 AND is_not_trusted=0)
BEGIN RAISERROR('Trusted V1 starter journal constraint is required. Nothing changed.',16,1); RETURN; END;

IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion'))<>6
 OR EXISTS(SELECT 1 FROM sys.parameters AS P
      WHERE P.object_id=OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion') AND
       (P.parameter_id NOT BETWEEN 1 AND 6
        OR P.name<>CASE P.parameter_id WHEN 1 THEN N'@UserNum' WHEN 2 THEN N'@ChaNum'
             WHEN 3 THEN N'@FieldServerID' WHEN 4 THEN N'@Channel'
             WHEN 5 THEN N'@LeaseToken' WHEN 6 THEN N'@Result' END
        OR P.system_type_id<>CASE WHEN P.parameter_id=5 THEN 36 ELSE 56 END
        OR P.user_type_id<>P.system_type_id
        OR P.max_length<>CASE WHEN P.parameter_id=5 THEN 16 ELSE 4 END
        OR P.is_output<>CASE WHEN P.parameter_id=6 THEN 1 ELSE 0 END))
BEGIN RAISERROR('Finish procedure signature differs from V1. Nothing changed.',16,1); RETURN; END;

DECLARE @Definition nvarchar(max);
SET @Definition=OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion'));
IF @Definition IS NULL OR @Definition NOT LIKE N'%RanLifeStarterPotionJournal_v1%'
BEGIN RAISERROR('Only the known V1 finish procedure may be upgraded. Nothing changed.',16,1); RETURN; END;
IF @Definition LIKE N'%RanLifeStarterPotionFinishRecovery_v2%'
BEGIN SELECT N'PASS_STARTER_POTION_FINISH_RECOVERY_V2_ALREADY_PRESENT' AS MigrationResult; RETURN; END;
IF @Definition NOT LIKE N'%DesiredRevision=@Revision AND LeaseToken=@LeaseToken%'
 OR @Definition NOT LIKE N'%UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE()%'
BEGIN RAISERROR('Existing V1 finish body differs; review it before upgrading. Nothing changed.',16,1); RETURN; END;

BEGIN TRY
 BEGIN TRANSACTION;
 EXEC(N'ALTER PROCEDURE dbo.sp_FinishRanLifeStarterPotion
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
   OR @LeaseToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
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
 END;');
 COMMIT TRANSACTION;
 SELECT N'PASS_STARTER_POTION_FINISH_RECOVERY_V2' AS MigrationResult;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @Message nvarchar(2048);
 SET @Message=ERROR_MESSAGE();
 RAISERROR(@Message,16,1);
 RETURN;
END CATCH;
