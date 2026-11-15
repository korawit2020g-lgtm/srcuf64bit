/* Read-only diagnostic. Select the GAME database used by Agent and Field
   (normally RanGame1) in SSMS before running. No UPDATE/DELETE/ALTER/lease reset. */
SET NOCOUNT ON;

SELECT CONVERT(nvarchar(128),SERVERPROPERTY('ServerName')) AS SqlServer,
       DB_NAME() AS SelectedGameDatabase,GETDATE() AS CheckedAt;

IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL
BEGIN
    SELECT N'SELECT_GAME_DATABASE_WITH_RANLIFEAI' AS AuditResult;
    RETURN;
END;

SELECT DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,
       DesiredFieldServerID,DesiredChannel,
       COUNT(*) AS AssignedCount,
       SUM(CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END) AS EnabledUsableCount,
       MIN(DesiredRevision) AS MinRevision,MAX(DesiredRevision) AS MaxRevision,
       MAX(DesiredUpdatedAt) AS LastAssignmentAt
FROM dbo.RanLifeAI
WHERE UserNum BETWEEN 20000 AND 20499
GROUP BY DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,
         DesiredFieldServerID,DesiredChannel
ORDER BY DesiredActive DESC,DesiredMode,DesiredMapMain,DesiredMapSub;

SELECT TOP (50) R.UserNum,R.ChaNum,R.AIName,R.Enabled,R.LifecycleState,
       R.DesiredMode,R.DesiredActive,R.DesiredMapMain,R.DesiredMapSub,
       R.DesiredFieldServerID,R.DesiredChannel,R.DesiredRadius,R.DesiredRevision,
       C.UserNum AS CharacterUserNum,C.ChaName,C.ChaLevel,C.ChaSchool,C.ChaDeleted,
       CASE WHEN C.ChaNum IS NULL THEN N'CHARACTER_MISSING'
            WHEN C.UserNum<>R.UserNum OR C.ChaNum<>R.UserNum THEN N'IDENTITY_MISMATCH'
            WHEN CONVERT(varbinary(8000),RTRIM(CONVERT(varchar(33),R.AIName)))<>
                 CONVERT(varbinary(8000),RTRIM(C.ChaName)) THEN N'NAME_MISMATCH'
            ELSE N'IDENTITY_MATCH_ONLY_NOT_RUNTIME_PROOF' END AS IdentityCheck,
       CASE WHEN R.LeaseToken IS NULL THEN 0 ELSE 1 END AS HasLease,
       R.LeaseFieldServerID,R.LeaseUntil
FROM dbo.RanLifeAI AS R
LEFT JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum
WHERE R.UserNum BETWEEN 20000 AND 20499 AND R.DesiredActive=1
ORDER BY R.UserNum;

/* One malformed row can invalidate the worker's whole desired-state snapshot,
   even if that row is not part of the group just assigned. */
SELECT UserNum,ChaNum,DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,
       DesiredFieldServerID,DesiredChannel,DesiredRadius,DesiredRevision
FROM dbo.RanLifeAI
WHERE UserNum BETWEEN 20000 AND 20499 AND ChaNum IS NOT NULL
  AND LifecycleState IN(1,2,3)
  AND (ChaNum<>UserNum OR DesiredRevision<0 OR DesiredMode NOT BETWEEN 0 AND 3
    OR DesiredMapMain NOT BETWEEN 0 AND 65534 OR DesiredMapSub NOT BETWEEN 0 AND 65534
    OR DesiredRadius<0 OR DesiredFieldServerID<0 OR DesiredChannel<0
    OR (DesiredMode=0 AND (DesiredActive<>0 OR DesiredRadius<>0
        OR DesiredMapMain<>0 OR DesiredMapSub<>0 OR DesiredFieldServerID<>0 OR DesiredChannel<>0))
    OR (DesiredMode=1 AND (UserNum NOT BETWEEN 20050 AND 20499 OR DesiredRadius NOT BETWEEN 50 AND 300))
    OR (DesiredMode=2 AND (UserNum NOT BETWEEN 20000 AND 20024 OR DesiredMapMain<>22 OR DesiredMapSub<>0 OR DesiredRadius<>0))
    OR (DesiredMode=3 AND (UserNum NOT BETWEEN 20025 AND 20049 OR DesiredMapMain<>22 OR DesiredMapSub<>0 OR DesiredRadius<>0)))
ORDER BY UserNum;

SELECT N'READ_ONLY_COMPLETE_NOT_A_RUNTIME_PASS' AS AuditResult;
