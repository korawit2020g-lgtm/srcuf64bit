/* READ ONLY: verifies fresh AI rows after 02. Does not execute provisioning,
   change roles/maps, reset leases or update any character/account/storage.
   Local #temp data only. Run in the target RanGame1 database.
   Binary lengths prove presence, not correctness of native deserialization.
   A passing SQL baseline does not certify live Agent/Field/game behavior.
*/
SET NOCOUNT ON;
SET LOCK_TIMEOUT 5000;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select the target RanGame1 database.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
 OR OBJECT_ID(N'dbo.UserInven',N'U') IS NULL
BEGIN RAISERROR('Required AI/character/storage table is missing.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM (VALUES
 (N'RanLifeAI',N'UserNum'),(N'RanLifeAI',N'ChaNum'),(N'RanLifeAI',N'AIName'),
 (N'ChaInfo',N'ChaNum'),(N'ChaInfo',N'UserNum'),(N'ChaInfo',N'ChaName'),(N'ChaInfo',N'SGNum'),
 (N'ChaInfo',N'ChaLevel'),(N'ChaInfo',N'ChaClass'),(N'ChaInfo',N'ChaSchool'),(N'ChaInfo',N'ChaSex'),
 (N'ChaInfo',N'ChaDeleted'),(N'ChaInfo',N'GuNum'),(N'ChaInfo',N'ChaStartMap'),
 (N'ChaInfo',N'ChaHP'),(N'ChaInfo',N'ChaMP'),(N'ChaInfo',N'ChaSP'),
 (N'ChaInfo',N'ChaSkills'),(N'ChaInfo',N'ChaSkillSlot'),(N'ChaInfo',N'ChaActionSlot'),
 (N'ChaInfo',N'ChaPutOnItems'),(N'ChaInfo',N'ChaInven'),(N'ChaInfo',N'ChaQuest'),
 (N'ChaInfo',N'ChaItemFood'),(N'ChaInfo',N'ChaActivity'),(N'ChaInfo',N'ChaCodex'),
 (N'UserInven',N'UserNum'),(N'UserInven',N'SGNum'),(N'UserInven',N'UserMoney'),(N'UserInven',N'UserInven')) R(T,C)
 WHERE COL_LENGTH(N'dbo.'+R.T,R.C) IS NULL)
BEGIN RAISERROR('Required verification columns are missing; use the complete read-only AI audit.',16,1); RETURN; END;
IF OBJECT_ID(N'tempdb..#RLFreshVerify') IS NOT NULL DROP TABLE #RLFreshVerify;
CREATE TABLE #RLFreshVerify
 (UserNum int,ExpectedChaNum int,AIName nvarchar(33),ActualUserNum int NULL,ActualChaNum int NULL,
  ChaName nvarchar(4000) NULL,LevelNum int NULL,SchoolNum int NULL,ClassID int NULL,SexNum int NULL,
  SkillsBytes int NULL,SkillSlotBytes int NULL,ActionSlotBytes int NULL,EquipmentBytes int NULL,
  InventoryBytes int NULL,QuestBytes int NULL,FoodBytes int NULL,ActivityBytes int NULL,CodexBytes int NULL,
  ResultCode varchar(80));
BEGIN TRY
 EXEC(N'INSERT #RLFreshVerify
  SELECT R.UserNum,R.ChaNum,R.AIName,C.UserNum,C.ChaNum,C.ChaName,C.ChaLevel,C.ChaSchool,C.ChaClass,C.ChaSex,
   DATALENGTH(C.ChaSkills),DATALENGTH(C.ChaSkillSlot),DATALENGTH(C.ChaActionSlot),DATALENGTH(C.ChaPutOnItems),
   DATALENGTH(C.ChaInven),DATALENGTH(C.ChaQuest),DATALENGTH(C.ChaItemFood),DATALENGTH(C.ChaActivity),DATALENGTH(C.ChaCodex),
   CASE WHEN R.ChaNum IS NULL OR R.ChaNum<>R.UserNum THEN ''REGISTRY_ID_MISMATCH''
    WHEN C.ChaNum IS NULL THEN ''CHARACTER_MISSING''
    WHEN C.UserNum IS NULL OR C.UserNum<>R.UserNum THEN ''CHARACTER_OTHER_OWNER''
    WHEN C.ChaName IS NULL OR R.AIName IS NULL
     OR DATALENGTH(CONVERT(nvarchar(4000),C.ChaName))<>DATALENGTH(R.AIName)
     OR CONVERT(varbinary(8000),CONVERT(nvarchar(4000),C.ChaName))<>CONVERT(varbinary(8000),R.AIName) THEN ''EXACT_NAME_MISMATCH''
    WHEN ISNULL(C.ChaLevel,0)<>1 OR ISNULL(C.SGNum,-1)<>0 OR ISNULL(C.GuNum,-1)<>0 OR ISNULL(C.ChaDeleted,-1)<>0 THEN ''NOT_FRESH_LEVEL1_DEFAULTS''
    WHEN ISNULL(C.ChaSchool,-1)<>(R.UserNum-20000)%3
     OR ISNULL(C.ChaClass,-1)<>CASE ((R.UserNum-20000)/3)%8 WHEN 0 THEN 1 WHEN 1 THEN 64 WHEN 2 THEN 2 WHEN 3 THEN 128
      WHEN 4 THEN 256 WHEN 5 THEN 4 WHEN 6 THEN 512 ELSE 8 END
     OR ISNULL(C.ChaSex,-1)<>CASE WHEN C.ChaClass IN(1,2,256,512) THEN 1 ELSE 0 END
     OR ISNULL(C.ChaStartMap,-1)<>2+C.ChaSchool*3 THEN ''NATIVE_PROFILE_MISMATCH''
    WHEN ISNULL(C.ChaHP,0)<=0 OR (C.ChaHP & 65535)=0 OR (C.ChaHP & 65535)<>((C.ChaHP/65536) & 65535)
     OR ISNULL(C.ChaMP,0)<=0 OR (C.ChaMP & 65535)=0 OR (C.ChaMP & 65535)<>((C.ChaMP/65536) & 65535)
     OR ISNULL(C.ChaSP,0)<=0 OR (C.ChaSP & 65535)=0 OR (C.ChaSP & 65535)<>((C.ChaSP/65536) & 65535) THEN ''NOT_FULL_POSITIVE_RESOURCES''
    WHEN ISNULL(DATALENGTH(C.ChaSkills),0)=0 OR ISNULL(DATALENGTH(C.ChaSkillSlot),0)=0 OR ISNULL(DATALENGTH(C.ChaActionSlot),0)=0
     OR ISNULL(DATALENGTH(C.ChaPutOnItems),0)=0 OR ISNULL(DATALENGTH(C.ChaInven),0)=0 OR ISNULL(DATALENGTH(C.ChaQuest),0)=0
     OR ISNULL(DATALENGTH(C.ChaItemFood),0)=0 OR ISNULL(DATALENGTH(C.ChaActivity),0)=0 OR ISNULL(DATALENGTH(C.ChaCodex),0)=0 THEN ''NATIVE_BLOB_MISSING''
    WHEN (SELECT COUNT(*) FROM dbo.UserInven U WHERE U.UserNum=R.UserNum)<>1 THEN ''STORAGE_COUNT_NOT_ONE''
    WHEN NOT EXISTS(SELECT 1 FROM dbo.UserInven U WHERE U.UserNum=R.UserNum AND U.SGNum=0 AND U.UserMoney=0 AND DATALENGTH(U.UserInven)=0) THEN ''STORAGE_NOT_FRESH_EMPTY''
    ELSE ''PASS_FRESH_ROW'' END
  FROM dbo.RanLifeAI R LEFT JOIN dbo.ChaInfo C ON C.ChaNum=R.UserNum
  WHERE R.UserNum BETWEEN 20000 AND 20499;');
 SELECT CASE WHEN COUNT(*)=500 AND COUNT(DISTINCT UserNum)=500
   AND SUM(CASE WHEN ResultCode='PASS_FRESH_ROW' THEN 0 ELSE 1 END)=0
  THEN N'PASS_FRESH_SQL_BASELINE_500_NOT_RUNTIME_PASS' ELSE N'FAIL_FRESH_SQL_BASELINE' END AS VerifyResult,
  CONVERT(nvarchar(128),SERVERPROPERTY('ServerName')) AS SqlServer,DB_NAME() AS GameDatabase,
  GETDATE() AS CheckedAt,COUNT(*) AS JoinedRegistryRows,COUNT(DISTINCT UserNum) AS UniqueAIIdentities,
  SUM(CASE WHEN ResultCode='PASS_FRESH_ROW' THEN 1 ELSE 0 END) AS VerifiedFreshRows
 FROM #RLFreshVerify;
 SELECT ResultCode,COUNT(*) AS FindingCount FROM #RLFreshVerify GROUP BY ResultCode ORDER BY ResultCode;
 SELECT SchoolNum,ClassID,SexNum,COUNT(*) AS NativeProfileCount FROM #RLFreshVerify
  GROUP BY SchoolNum,ClassID,SexNum ORDER BY ClassID,SexNum,SchoolNum;
 SELECT * FROM #RLFreshVerify WHERE ResultCode<>'PASS_FRESH_ROW' ORDER BY UserNum;
 IF COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMode') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredActive') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMapMain') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMapSub') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredFieldServerID') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredChannel') IS NOT NULL
 BEGIN
  EXEC(N'SELECT DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,DesiredFieldServerID,DesiredChannel,COUNT(*) AS AssignedCount
   FROM dbo.RanLifeAI WHERE UserNum BETWEEN 20000 AND 20499
   GROUP BY DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,DesiredFieldServerID,DesiredChannel
   ORDER BY DesiredActive DESC,DesiredMode,DesiredMapMain,DesiredMapSub;
   SELECT N''REVIEW_LEVEL1_SCHOOL_MAP_NO_ASSIGNMENT_CHANGED'' AS ReviewResult,
    R.UserNum,R.AIName,V.SchoolNum,R.DesiredMapMain,R.DesiredMapSub
   FROM dbo.RanLifeAI R JOIN #RLFreshVerify V ON V.UserNum=R.UserNum
   WHERE R.DesiredActive=1 AND R.DesiredMode=1 AND R.DesiredMapSub=0
    AND ((R.DesiredMapMain=2 AND V.SchoolNum<>0) OR (R.DesiredMapMain=5 AND V.SchoolNum<>1)
     OR (R.DesiredMapMain=8 AND V.SchoolNum<>2));');
 END;
 SELECT N'END_FRESH_AI_READ_ONLY_VERIFICATION' AS ReportEnd,
  N'Fresh baseline only. No character, registry, group, map, account or lease was changed. Test live Agent/Field separately.' AS ScopeLimit;
END TRY
BEGIN CATCH
 DECLARE @Error nvarchar(2048);
 SET @Error=ERROR_MESSAGE();
 SELECT N'VERIFICATION_READ_FAILED' AS VerifyResult,@Error AS Detail;
 RAISERROR('%s',16,1,@Error);
END CATCH;
SET LOCK_TIMEOUT -1;
