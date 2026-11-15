/* Read-only verification. Does not prove runtime combat/AFK rewards. */
USE [RanGame1];
SET NOCOUNT ON;
SELECT @@SERVERNAME AS SqlServer,DB_NAME() AS SelectedDatabase,
 COUNT(*) AS RegistryRows,MIN(R.UserNum) AS FirstAIUserNum,MAX(R.UserNum) AS LastAIUserNum,
 SUM(CASE WHEN C.ChaNum IS NOT NULL THEN 1 ELSE 0 END) AS LinkedCharacters,
 SUM(CASE WHEN R.Enabled=1 AND R.LifecycleState=1 THEN 1 ELSE 0 END) AS ReadyIdentities
FROM dbo.RanLifeAI R LEFT JOIN dbo.ChaInfo C
 ON C.ChaNum=R.ChaNum AND C.UserNum=R.UserNum AND C.ChaDeleted=0
 AND CONVERT(nvarchar(33),C.ChaName)=R.AIName;
SELECT DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,DesiredFieldServerID,DesiredChannel,COUNT(*) AS AssignedCount
FROM dbo.RanLifeAI GROUP BY DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,DesiredFieldServerID,DesiredChannel
ORDER BY DesiredMode,DesiredActive DESC,DesiredMapMain,DesiredMapSub;
SELECT C.ChaSchool,C.ChaClass,C.ChaSex,C.ChaLevel,COUNT(*) AS CharacterCount
FROM dbo.RanLifeAI R JOIN dbo.ChaInfo C ON C.ChaNum=R.ChaNum AND C.UserNum=R.UserNum
GROUP BY C.ChaSchool,C.ChaClass,C.ChaSex,C.ChaLevel ORDER BY C.ChaSchool,C.ChaClass,C.ChaSex;

