/* Run in RanGame1. READ ONLY: two result sets, no reset, grant or token output.
   Includes EVERY registered hunter identity 20050..20499, even disabled or
   unassigned rows. A missing receipt means Field has not committed a claim;
   it does not prove the journal or player inventory is missing.
   SQL eligibility is NOT proof that a Field actor is loaded/alive/ready.
   Never delete/reset State1. Review existing inventory and save before any
   reconciliation that marks it completed; reconciliation must never regrant. */
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1. Read-only audit did not run.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
 OR OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NULL
BEGIN RAISERROR('Required AI, character or starter journal table is missing.',16,1); RETURN; END;
DECLARE @Now datetime;
SET @Now=GETDATE();

SELECT @@SERVERNAME AS SqlServer,DB_NAME() AS GameDatabase,@Now AS DbNow,
 COUNT(*) AS RegisteredHunters,
 ISNULL(SUM(CASE WHEN C.ChaNum IS NOT NULL THEN 1 ELSE 0 END),0) AS ExactOwnedCharacters,
 ISNULL(SUM(CASE WHEN R.Enabled=1 AND R.DesiredMode=1 AND R.DesiredActive=1 THEN 1 ELSE 0 END),0) AS ActiveHuntAssignments,
 ISNULL(SUM(CASE WHEN R.LifecycleState=2 AND R.LeaseToken IS NOT NULL AND R.LeaseUntil>=@Now THEN 1 ELSE 0 END),0) AS CurrentRuntimeLeases,
 ISNULL(SUM(CASE WHEN J.UserNum IS NULL THEN 1 ELSE 0 END),0) AS NoReceipt,
 ISNULL(SUM(CASE WHEN J.State=1 THEN 1 ELSE 0 END),0) AS PendingReceipt,
 ISNULL(SUM(CASE WHEN J.State=2 THEN 1 ELSE 0 END),0) AS CompletedReceipt,
 ISNULL(SUM(CASE WHEN J.UserNum IS NULL AND C.ChaNum IS NOT NULL
      AND R.Enabled=1 AND R.LifecycleState=2 AND R.DesiredMode=1 AND R.DesiredActive=1
      AND R.DesiredRevision>0 AND R.DesiredFieldServerID>=0 AND R.DesiredChannel>=0
      AND R.LeaseFieldServerID=R.DesiredFieldServerID AND R.LeaseUntil>=@Now
      AND R.LeaseToken IS NOT NULL
      AND R.LeaseToken<>CONVERT(uniqueidentifier,'00000000-0000-0000-0000-000000000000') THEN 1 ELSE 0 END),0) AS NoReceiptSqlEligibleNeedsField,
 ISNULL(SUM(CASE WHEN J.State=1 AND (J.DesiredRevision<>ISNULL(R.DesiredRevision,-1)
      OR R.LeaseToken IS NULL OR J.LeaseToken<>R.LeaseToken
      OR J.FieldServerID<>ISNULL(R.DesiredFieldServerID,-1) OR J.Channel<>ISNULL(R.DesiredChannel,-1)) THEN 1 ELSE 0 END),0) AS PendingChangedFence,
 N'READ_ONLY_SQL_GATES_NOT_RUNTIME_PROOF' AS AuditResult
FROM dbo.RanLifeAI AS R
LEFT JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum AND C.UserNum=R.UserNum
 AND C.ChaNum=R.UserNum AND C.ChaDeleted=0
LEFT JOIN dbo.RanLifeStarterPotionGrant AS J ON J.UserNum=R.UserNum
WHERE R.UserNum BETWEEN 20050 AND 20499;

SELECT R.UserNum,R.ChaNum,R.AIName,R.Enabled,R.LifecycleState,
 CASE WHEN C.ChaNum IS NOT NULL THEN 1 ELSE 0 END AS ExactOwnedCharacter,
 R.DesiredMode,R.DesiredActive,R.DesiredMapMain,R.DesiredMapSub,
 R.DesiredFieldServerID,R.DesiredChannel,R.DesiredRevision,
 R.LeaseFieldServerID,R.LeaseUntil,R.LastSavedAt,
 J.State AS ReceiptState,J.DesiredRevision AS ClaimRevision,
 J.FieldServerID AS ClaimField,J.Channel AS ClaimChannel,J.ClaimedAt,J.CompletedAt,
 CASE WHEN J.UserNum IS NULL THEN NULL
      WHEN J.DesiredRevision=R.DesiredRevision THEN 1 ELSE 0 END AS SameRevision,
 CASE WHEN J.UserNum IS NULL THEN NULL
      WHEN J.LeaseToken=R.LeaseToken THEN 1 ELSE 0 END AS SameLease,
 CASE WHEN C.ChaNum IS NULL THEN N'CHARACTER_LINK_MISSING_OR_MISMATCH'
      WHEN ISNULL(R.Enabled,0)<>1 THEN N'DISABLED'
      WHEN ISNULL(R.DesiredMode,0)<>1 OR ISNULL(R.DesiredActive,0)<>1 THEN N'NO_ACTIVE_HUNT_ASSIGNMENT'
      WHEN ISNULL(R.LifecycleState,0)<>2 THEN N'NO_RUNTIME_LEASE_STATE'
      WHEN R.LeaseToken IS NULL OR R.LeaseUntil IS NULL OR R.LeaseUntil<@Now
        OR R.LeaseToken=CONVERT(uniqueidentifier,'00000000-0000-0000-0000-000000000000') THEN N'LEASE_NOT_CURRENT'
      WHEN ISNULL(R.DesiredFieldServerID,-1)<0 OR ISNULL(R.DesiredChannel,-1)<0
        OR ISNULL(R.LeaseFieldServerID,-1)<>R.DesiredFieldServerID THEN N'FIELD_OR_CHANNEL_REVIEW'
      WHEN ISNULL(R.DesiredRevision,0)<=0 THEN N'INVALID_DESIRED_REVISION'
      ELSE N'SQL_ELIGIBLE_FIELD_RUNTIME_MUST_CALL_CLAIM' END AS CurrentSqlGate,
 CASE WHEN J.UserNum IS NULL THEN N'NO_RECEIPT_NEVER_CLAIMED'
      WHEN J.ChaNum<>ISNULL(R.ChaNum,-1) OR J.KitVersion<>1 THEN N'RECEIPT_IDENTITY_REVIEW'
      WHEN J.State=2 THEN N'COMPLETE_NEVER_REGRANT'
      WHEN J.State=1 AND (J.DesiredRevision<>ISNULL(R.DesiredRevision,-1) OR R.LeaseToken IS NULL
        OR J.LeaseToken<>R.LeaseToken OR J.FieldServerID<>ISNULL(R.DesiredFieldServerID,-1)
        OR J.Channel<>ISNULL(R.DesiredChannel,-1)) THEN N'PENDING_CHANGED_FENCE_REVIEW_EXISTING_KIT'
      WHEN J.State=1 THEN N'PENDING_SAME_FENCE_REVIEW_EXISTING_KIT_AND_SAVE'
      ELSE N'RECEIPT_STATE_REVIEW' END AS ReceiptStatus
FROM dbo.RanLifeAI AS R
LEFT JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum AND C.UserNum=R.UserNum
 AND C.ChaNum=R.UserNum AND C.ChaDeleted=0
LEFT JOIN dbo.RanLifeStarterPotionGrant AS J ON J.UserNum=R.UserNum
WHERE R.UserNum BETWEEN 20050 AND 20499
ORDER BY CASE WHEN J.State=1 THEN 0 WHEN J.UserNum IS NULL THEN 1 ELSE 2 END,R.UserNum;
