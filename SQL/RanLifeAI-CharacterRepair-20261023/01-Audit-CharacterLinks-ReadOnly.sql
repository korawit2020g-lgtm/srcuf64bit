/* Select RanGame1 in SSMS. Read-only: only #RLAudit* local temp tables.
   Separates absent ChaNum from wrong owner/other character IDs.
   Name matches are candidates ONLY, never permission to adopt a character.
   No account credentials, inventory blobs or player money are selected. */
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1. No changes made.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
BEGIN RAISERROR('RanLifeAI/ChaInfo is missing or inaccessible.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM (VALUES(N'RanLifeAI',N'UserNum'),(N'RanLifeAI',N'ChaNum'),
 (N'RanLifeAI',N'AIName'),(N'ChaInfo',N'UserNum'),(N'ChaInfo',N'ChaNum'),
 (N'ChaInfo',N'ChaName'),(N'ChaInfo',N'ChaDeleted')) AS R(T,C)
 WHERE COL_LENGTH(N'dbo.'+R.T,R.C) IS NULL)
BEGIN RAISERROR('Required character-link columns are missing.',16,1); RETURN; END;

IF OBJECT_ID(N'tempdb..#RLAuditLinks') IS NOT NULL DROP TABLE #RLAuditLinks;
IF OBJECT_ID(N'tempdb..#RLAuditAccounts') IS NOT NULL DROP TABLE #RLAuditAccounts;
CREATE TABLE #RLAuditAccounts(UserNum int,AccountObject nvarchar(257));
CREATE TABLE #RLAuditLinks(UserNum int,ExpectedChaNum int NULL,AIName nvarchar(4000),
 ActualOwner int NULL,ActualChaName nvarchar(4000) NULL,Deleted int NULL,
 SameOwnerOtherCharacters int,NameCandidates int,LinkStatus varchar(70));

DECLARE @AccountCheck bit;
SET @AccountCheck=0;
IF OBJECT_ID(N'RanUser.dbo.UserInfo',N'U') IS NOT NULL
 AND COL_LENGTH(N'RanUser.dbo.UserInfo',N'UserNum') IS NOT NULL
BEGIN TRY
 EXEC(N'INSERT #RLAuditAccounts SELECT UserNum,N''RanUser.dbo.UserInfo''
 FROM RanUser.dbo.UserInfo WHERE UserNum BETWEEN 20000 AND 20499;');
 SET @AccountCheck=1;
END TRY BEGIN CATCH
 SELECT N'ACCOUNT_COLLISION_CHECK_FAILED' AS Warning,ERROR_MESSAGE() AS Detail;
END CATCH;
IF OBJECT_ID(N'RanUser.dbo.FullUserInfo') IS NOT NULL
 AND COL_LENGTH(N'RanUser.dbo.FullUserInfo',N'UserNum') IS NOT NULL
BEGIN TRY
 EXEC(N'INSERT #RLAuditAccounts SELECT UserNum,N''RanUser.dbo.FullUserInfo''
 FROM RanUser.dbo.FullUserInfo WHERE UserNum BETWEEN 20000 AND 20499;');
END TRY BEGIN CATCH
 SELECT N'FULL_ACCOUNT_COLLISION_CHECK_FAILED' AS Warning,ERROR_MESSAGE() AS Detail;
END CATCH;

EXEC(N'INSERT #RLAuditLinks
 SELECT R.UserNum,R.ChaNum,R.AIName,C.UserNum,C.ChaName,C.ChaDeleted,
  (SELECT COUNT(*) FROM dbo.ChaInfo AS O WHERE O.UserNum=R.UserNum AND (R.ChaNum IS NULL OR O.ChaNum<>R.ChaNum)),
  (SELECT COUNT(*) FROM dbo.ChaInfo AS N WHERE N.ChaName=CONVERT(varchar(33),R.AIName)),
  CASE WHEN EXISTS(SELECT 1 FROM #RLAuditAccounts AS A WHERE A.UserNum=R.UserNum)
    THEN ''REAL_ACCOUNT_ID_COLLISION_DO_NOT_REPAIR''
   WHEN R.ChaNum IS NULL OR R.ChaNum<>R.UserNum OR R.ChaNum NOT BETWEEN 20000 AND 20499
    THEN ''REGISTRY_ID_MISMATCH_REVIEW_ONLY''
   WHEN C.ChaNum IS NOT NULL AND C.UserNum<>R.UserNum
    THEN ''CHA_EXISTS_WRONG_OWNER_DO_NOT_ADOPT''
   WHEN C.ChaNum IS NOT NULL AND C.UserNum IS NULL
    THEN ''CHA_EXISTS_NULL_OWNER_REVIEW_ONLY''
   WHEN C.ChaNum IS NOT NULL AND C.ChaDeleted<>0
    THEN ''EXACT_ID_BUT_DELETED_REVIEW_ONLY''
   WHEN C.ChaNum IS NOT NULL AND
    (C.ChaName IS NULL OR
     CONVERT(varbinary(8000),CONVERT(nvarchar(4000),C.ChaName))<>
     CONVERT(varbinary(8000),CONVERT(nvarchar(4000),R.AIName)))
    THEN ''EXACT_ID_BUT_NAME_DIFFERS_REVIEW_ONLY''
   WHEN C.ChaNum IS NOT NULL THEN ''EXACT_LINK_OK''
   WHEN EXISTS(SELECT 1 FROM dbo.ChaInfo AS O WHERE O.UserNum=R.UserNum)
    THEN ''EXPECTED_CHA_MISSING_OWNER_HAS_OTHER_CHA''
   WHEN EXISTS(SELECT 1 FROM dbo.ChaInfo AS N WHERE N.ChaName=CONVERT(varchar(33),R.AIName))
    THEN ''EXPECTED_CHA_MISSING_NAME_EXISTS_ELSEWHERE''
   ELSE ''CHARACTER_ROW_MISSING'' END
 FROM dbo.RanLifeAI AS R LEFT JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum
 WHERE R.UserNum BETWEEN 20000 AND 20499;');

SELECT N'CHARACTER_LINK_AUDIT_ONLY' AS AuditResult,
 CONVERT(nvarchar(128),SERVERPROPERTY('ServerName')) AS SqlServer,DB_NAME() AS GameDatabase,
 GETDATE() AS CheckedAt,@AccountCheck AS RanUserInfoCollisionCheckCompleted,
 (SELECT COUNT(*) FROM #RLAuditLinks) AS RegistryRows,
 (SELECT COUNT(*) FROM #RLAuditLinks WHERE LinkStatus='CHARACTER_ROW_MISSING') AS MissingWithoutCandidate,
 (SELECT COUNT(*) FROM #RLAuditLinks WHERE LinkStatus='CHA_EXISTS_WRONG_OWNER_DO_NOT_ADOPT') AS WrongOwnerRows,
 CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo')) AS CurrentCharacterIdentity;
SELECT LinkStatus,COUNT(*) AS AICount FROM #RLAuditLinks GROUP BY LinkStatus ORDER BY LinkStatus;
SELECT * FROM #RLAuditLinks ORDER BY LinkStatus,UserNum;

/* Show actual IDs for candidate matches; no automatic owner/ID edits. */
EXEC(N'SELECT R.UserNum AS ExpectedUserNum,R.ChaNum AS ExpectedChaNum,R.AIName,
 C.UserNum AS ActualUserNum,C.ChaNum AS ActualChaNum,C.ChaName,C.ChaDeleted,
 CASE WHEN C.ChaNum=R.ChaNum THEN ''SAME_CHARACTER_ID''
      WHEN C.UserNum=R.UserNum THEN ''SAME_OWNER_OTHER_ID'' ELSE ''NAME_CANDIDATE_ONLY'' END AS Relation
 FROM dbo.RanLifeAI AS R JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum OR C.UserNum=R.UserNum
  OR C.ChaName=CONVERT(varchar(33),R.AIName)
 WHERE R.UserNum BETWEEN 20000 AND 20499
 AND NOT EXISTS(SELECT 1 FROM dbo.ChaInfo AS E WHERE E.UserNum=R.UserNum AND E.ChaNum=R.ChaNum)
 ORDER BY R.UserNum,C.ChaNum;');
SELECT * FROM #RLAuditAccounts ORDER BY UserNum,AccountObject;

/* Trigger/FK metadata supports the separate guarded restore, without running them. */
SELECT T.name AS TriggerName,OBJECT_NAME(T.parent_id) AS ParentTable,T.is_disabled,
 DATALENGTH(M.definition) AS DefinitionBytes
FROM sys.triggers AS T LEFT JOIN sys.sql_modules AS M ON M.object_id=T.object_id
WHERE T.parent_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'));
SELECT F.name AS ForeignKeyName,OBJECT_NAME(F.parent_object_id) AS ChildTable,
 OBJECT_NAME(F.referenced_object_id) AS ReferencedTable,F.is_disabled,F.is_not_trusted
FROM sys.foreign_keys AS F
WHERE F.parent_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'))
 OR F.referenced_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'));
SELECT N'END_READ_ONLY_CHARACTER_LINK_AUDIT' AS ReportEnd,
 N'Missing rows need a verified original AI backup. Conflicting IDs are never automatically adopted.' AS ScopeLimit;
