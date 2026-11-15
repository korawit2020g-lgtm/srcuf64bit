/* READ ONLY. Select RanGame1. No token, password or player data output. */
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NULL
BEGIN SELECT N'RUN_01_STARTER_POTION_MIGRATION_FIRST' AS AuditResult; RETURN; END;
SELECT State,CASE State WHEN 1 THEN N'PENDING_REVIEW_NEVER_REGRANT'
    WHEN 2 THEN N'SAVED_COMPLETE' ELSE N'UNKNOWN' END AS GrantStatus,COUNT(*) AS AICount
FROM dbo.RanLifeStarterPotionGrant GROUP BY State ORDER BY State;
SELECT G.UserNum,G.ChaNum,R.AIName,G.State,G.ClaimedAt,G.CompletedAt,
    R.DesiredMode,R.DesiredActive,R.DesiredMapMain,R.DesiredMapSub,
    CASE WHEN G.State=1 THEN N'REVIEW_INVENTORY_AND_SAVE_DO_NOT_DELETE_RECEIPT'
         ELSE N'FIRST_KIT_SAVED_NO_REPEAT_GRANT' END AS AuditResult
FROM dbo.RanLifeStarterPotionGrant AS G
LEFT JOIN dbo.RanLifeAI AS R ON R.UserNum=G.UserNum AND R.ChaNum=G.ChaNum
ORDER BY G.UserNum;
