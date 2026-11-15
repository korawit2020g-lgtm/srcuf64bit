/* RanLife AI: one-file SQL audit. SQL Server 2008+.
   Select the GAME database in SSMS (normally RanGame1), then execute ALL.
   Does NOT change a user table, procedure, group, character, item or lease.
   Only local #temp tables are written. No account/password data is read.
   Runtime maplist/INI/process state cannot be proved by SQL alone.
   AgentMaxClient below is the value supplied by the owner, NOT SQL discovery.
   Results are point-in-time diagnostics, not a transactionally frozen snapshot.
*/
SET NOCOUNT ON;
SET LOCK_TIMEOUT 5000;

DECLARE @AgentMaxClient int,@Reserve int,@Now datetime,@CharLoaded bit,@ByteNo int;
SET @AgentMaxClient=2000;
SET @Reserve=CASE WHEN @AgentMaxClient<=1 THEN 0
                 WHEN @AgentMaxClient/2>500 THEN 500 ELSE @AgentMaxClient/2 END;
SET @Now=GETDATE();
SET @CharLoaded=0;

/* Unique names let the entire file be re-run in the same SSMS window. */
IF OBJECT_ID(N'tempdb..#RLAuditIssues') IS NOT NULL DROP TABLE #RLAuditIssues;
IF OBJECT_ID(N'tempdb..#RLAuditSchema') IS NOT NULL DROP TABLE #RLAuditSchema;
IF OBJECT_ID(N'tempdb..#RLAuditAI') IS NOT NULL DROP TABLE #RLAuditAI;
IF OBJECT_ID(N'tempdb..#RLAuditDesired') IS NOT NULL DROP TABLE #RLAuditDesired;
IF OBJECT_ID(N'tempdb..#RLAuditChars') IS NOT NULL DROP TABLE #RLAuditChars;
IF OBJECT_ID(N'tempdb..#RLAuditIdentityRead') IS NOT NULL DROP TABLE #RLAuditIdentityRead;
IF OBJECT_ID(N'tempdb..#RLAuditDesiredRead') IS NOT NULL DROP TABLE #RLAuditDesiredRead;
IF OBJECT_ID(N'tempdb..#RLAuditBytes') IS NOT NULL DROP TABLE #RLAuditBytes;
IF OBJECT_ID(N'tempdb..#RLAuditNameFold') IS NOT NULL DROP TABLE #RLAuditNameFold;

CREATE TABLE #RLAuditIssues
(Severity varchar(8),CheckCode varchar(80),UserNum int NULL,ChaNum int NULL,Detail nvarchar(1500));
CREATE TABLE #RLAuditSchema
(ScopeName varchar(20),TableName sysname,ColumnName sysname,
 ExpectedType int NULL,ExpectedBytes int NULL,ExpectedNullable int NULL);
CREATE TABLE #RLAuditAI
(UserNum int,ChaNum int NULL,TemplateChaNum int,AIName nvarchar(4000),AIAnsi varchar(33),
 NameBytes varbinary(32),Enabled bit,LifecycleState int,LeaseField int NULL,
 HasLease bit,LeaseUntil datetime NULL,LastSavedAt datetime NULL,LastError nvarchar(255) NULL);
CREATE TABLE #RLAuditDesired
(UserNum int,ChaNum int NULL,ModeID int,Active bit,MapMain int,MapSub int,
 Radius int,FieldID int,ChannelID int,Revision bigint,Enabled bit,LifecycleState int);
CREATE TABLE #RLAuditChars
(UserNum int,ChaNum int,ChaName nvarchar(4000),NameAnsi varchar(33),NameBytes varbinary(32),
 Deleted int,LevelNum int,SchoolNum int,ServerGroup int,ClassID int,
 StartMap int,SaveMap int,GuSecede datetime NULL);

INSERT #RLAuditSchema VALUES
('REGISTRY','RanLifeAI','UserNum',56,4,0),
('REGISTRY','RanLifeAI','ChaNum',56,4,1),
('REGISTRY','RanLifeAI','TemplateChaNum',56,4,0),
('REGISTRY','RanLifeAI','AIName',231,66,0),
('REGISTRY','RanLifeAI','LifecycleState',48,1,0),
('REGISTRY','RanLifeAI','Enabled',104,1,0),
('REGISTRY','RanLifeAI','LeaseFieldServerID',56,4,1),
('REGISTRY','RanLifeAI','LeaseToken',36,16,1),
('REGISTRY','RanLifeAI','LeaseUntil',61,8,1),
('REGISTRY','RanLifeAI','LastSavedAt',61,8,1),
('REGISTRY','RanLifeAI','LastError',231,510,1),
('REGISTRY','RanLifeAI','CreatedAt',61,8,0),
('REGISTRY','RanLifeAI','UpdatedAt',61,8,0),
('REGISTRY','RanLifeAI','RowVersion',189,8,0),
('DESIRED','RanLifeAI','DesiredMode',48,1,0),
('DESIRED','RanLifeAI','DesiredActive',104,1,0),
('DESIRED','RanLifeAI','DesiredFieldServerID',56,4,0),
('DESIRED','RanLifeAI','DesiredChannel',56,4,0),
('DESIRED','RanLifeAI','DesiredMapMain',56,4,0),
('DESIRED','RanLifeAI','DesiredMapSub',56,4,0),
('DESIRED','RanLifeAI','DesiredRadius',56,4,0),
('DESIRED','RanLifeAI','DesiredRevision',127,8,0),
('DESIRED','RanLifeAI','DesiredUpdatedAt',61,8,NULL);

/* Actual Agent GetCharacterInfo(GLCHARAG_DATA) SELECT, plus join/deletion keys. */
INSERT #RLAuditSchema(ScopeName,TableName,ColumnName) VALUES
('AGENT_CHAR','ChaInfo','ChaNum'),('AGENT_CHAR','ChaInfo','UserNum'),
('AGENT_CHAR','ChaInfo','SGNum'),('AGENT_CHAR','ChaInfo','ChaName'),
('AGENT_CHAR','ChaInfo','ChaClass'),('AGENT_CHAR','ChaInfo','ChaBright'),
('AGENT_CHAR','ChaInfo','ChaStartMap'),('AGENT_CHAR','ChaInfo','ChaStartGate'),
('AGENT_CHAR','ChaInfo','ChaPosX'),('AGENT_CHAR','ChaInfo','ChaPosY'),('AGENT_CHAR','ChaInfo','ChaPosZ'),
('AGENT_CHAR','ChaInfo','ChaSaveMap'),('AGENT_CHAR','ChaInfo','ChaSavePosX'),
('AGENT_CHAR','ChaInfo','ChaSavePosY'),('AGENT_CHAR','ChaInfo','ChaSavePosZ'),
('AGENT_CHAR','ChaInfo','ChaSchool'),('AGENT_CHAR','ChaInfo','GuNum'),
('AGENT_CHAR','ChaInfo','ChaGuSecede'),('AGENT_CHAR','ChaInfo','ChaLevel'),
('AGENT_CHAR','ChaInfo','ChaContributionPoint'),('AGENT_CHAR','ChaInfo','ChaDeleted');

/* Additional fields read by Field GetCharacterInfo(SCHARDATA2).
   This is column existence only; it does not deserialize inventory/skill blobs. */
INSERT #RLAuditSchema(ScopeName,TableName,ColumnName) VALUES
('FIELD_CHAR','ChaInfo','ChaTribe'),('FIELD_CHAR','ChaInfo','ChaDex'),
('FIELD_CHAR','ChaInfo','ChaIntel'),('FIELD_CHAR','ChaInfo','ChaPower'),
('FIELD_CHAR','ChaInfo','ChaStrong'),('FIELD_CHAR','ChaInfo','ChaSpirit'),
('FIELD_CHAR','ChaInfo','ChaStrength'),('FIELD_CHAR','ChaInfo','ChaStRemain'),
('FIELD_CHAR','ChaInfo','ChaAttackP'),('FIELD_CHAR','ChaInfo','ChaDefenseP'),
('FIELD_CHAR','ChaInfo','ChaFightA'),('FIELD_CHAR','ChaInfo','ChaShootA'),
('FIELD_CHAR','ChaInfo','ChaSkillPoint'),('FIELD_CHAR','ChaInfo','ChaHP'),
('FIELD_CHAR','ChaInfo','ChaMP'),('FIELD_CHAR','ChaInfo','ChaSP'),('FIELD_CHAR','ChaInfo','ChaPK'),
('FIELD_CHAR','ChaInfo','ChaMoney'),('FIELD_CHAR','ChaInfo','ChaExp'),
('FIELD_CHAR','ChaInfo','ChaHair'),('FIELD_CHAR','ChaInfo','ChaFace'),
('FIELD_CHAR','ChaInfo','ChaLiving'),('FIELD_CHAR','ChaInfo','ChaInvenLine'),
('FIELD_CHAR','ChaInfo','ChaReturnMap'),('FIELD_CHAR','ChaInfo','ChaReturnPosX'),
('FIELD_CHAR','ChaInfo','ChaReturnPosY'),('FIELD_CHAR','ChaInfo','ChaReturnPosZ'),
('FIELD_CHAR','ChaInfo','ChaGuName'),('FIELD_CHAR','ChaInfo','ChaSex'),
('FIELD_CHAR','ChaInfo','ChaHairColor'),('FIELD_CHAR','ChaInfo','ChaReExp'),
('FIELD_CHAR','ChaInfo','ChaSpMID'),('FIELD_CHAR','ChaInfo','ChaSpSID'),
('FIELD_CHAR','ChaInfo','ChaScaleRange'),('FIELD_CHAR','ChaInfo','ChaCP'),
('FIELD_CHAR','ChaInfo','ChaActivityPoint'),('FIELD_CHAR','ChaInfo','ChaBadge'),
('FIELD_CHAR','ChaInfo','ChaPKScore'),('FIELD_CHAR','ChaInfo','ChaPKDeath'),
('FIELD_CHAR','ChaInfo','ChaEquipmentLockEnable'),('FIELD_CHAR','ChaInfo','ChaEquipmentLockStatus'),
('FIELD_CHAR','ChaInfo','ChaCWKill'),('FIELD_CHAR','ChaInfo','ChaCWDeath'),
('FIELD_CHAR','ChaInfo','ChaPKResu'),('FIELD_CHAR','ChaInfo','ChaMMR'),
('FIELD_CHAR','ChaInfo','ChaColorName'),('FIELD_CHAR','ChaInfo','ChaColorNameDate'),
('FIELD_CHAR','ChaInfo','ChaFeedStyle'),('FIELD_CHAR','ChaInfo','ChaFeedStyleDate'),
('FIELD_CHAR','ChaInfo','ChaPromisePoint'),('FIELD_CHAR','ChaInfo','ChaCodex');
INSERT #RLAuditSchema(ScopeName,TableName,ColumnName) VALUES
('FIELD_BLOB','ChaInfo','ChaSkills'),('FIELD_BLOB','ChaInfo','ChaSkillSlot'),
('FIELD_BLOB','ChaInfo','ChaActionSlot'),('FIELD_BLOB','ChaInfo','ChaQuest'),
('FIELD_BLOB','ChaInfo','ChaPutOnItems'),('FIELD_BLOB','ChaInfo','ChaInven'),
('FIELD_BLOB','ChaInfo','ChaCoolTime'),('FIELD_BLOB','ChaInfo','ChaItemFood'),
('FIELD_BLOB','ChaInfo','ChaActivity'),
('FIELD_STORAGE','UserInven','UserNum'),('FIELD_STORAGE','UserInven','SGNum'),
('FIELD_STORAGE','UserInven','UserMoney'),('FIELD_STORAGE','UserInven','ChaStorage2'),
('FIELD_STORAGE','UserInven','ChaStorage3'),('FIELD_STORAGE','UserInven','ChaStorage4'),
('FIELD_STORAGE','UserInven','UserInven');

INSERT #RLAuditIssues
SELECT 'BLOCK','SCHEMA_'+S.ScopeName,NULL,NULL,
 N'dbo.'+S.TableName+N'.'+S.ColumnName+N': missing column'
FROM #RLAuditSchema AS S
LEFT JOIN sys.columns AS C ON C.object_id=OBJECT_ID(N'dbo.'+S.TableName,N'U') AND C.name=S.ColumnName
WHERE C.column_id IS NULL;
INSERT #RLAuditIssues
SELECT CASE WHEN S.ScopeName='DESIRED' THEN 'BLOCK' ELSE 'WARN' END,
 'SCHEMA_'+S.ScopeName+CASE WHEN S.ScopeName='DESIRED' THEN '' ELSE '_NONCANONICAL' END,NULL,NULL,
 N'dbo.'+S.TableName+N'.'+S.ColumnName+N': noncanonical type/size/nullability; registry differences require compatibility review'
FROM #RLAuditSchema AS S
LEFT JOIN sys.columns AS C ON C.object_id=OBJECT_ID(N'dbo.'+S.TableName,N'U') AND C.name=S.ColumnName
WHERE C.column_id IS NOT NULL AND
 ((S.ExpectedType IS NOT NULL AND C.system_type_id<>S.ExpectedType)
 OR (S.ExpectedBytes IS NOT NULL AND C.max_length<>S.ExpectedBytes)
 OR (S.ExpectedNullable IS NOT NULL AND C.is_nullable<>S.ExpectedNullable));

/* Static references to optional/missing user columns would fail at compile
   time even inside IF. Only execute these complete queries after metadata checks. */
IF NOT EXISTS(SELECT 1 FROM #RLAuditIssues WHERE CheckCode='SCHEMA_REGISTRY')
BEGIN TRY
 EXEC(N'INSERT #RLAuditAI
 SELECT UserNum,ChaNum,TemplateChaNum,AIName,CONVERT(varchar(33),AIName),
 SUBSTRING(CONVERT(varbinary(8000),CONVERT(varchar(33),AIName)),1,32),
 Enabled,LifecycleState,LeaseFieldServerID,
 CASE WHEN LeaseToken IS NULL THEN 0 ELSE 1 END,LeaseUntil,LastSavedAt,LEFT(LastError,255)
 FROM dbo.RanLifeAI;');
END TRY
BEGIN CATCH
 INSERT #RLAuditIssues VALUES('BLOCK','READ_REGISTRY_FAILED',NULL,NULL,ERROR_MESSAGE());
END CATCH;

IF NOT EXISTS(SELECT 1 FROM #RLAuditIssues WHERE CheckCode='SCHEMA_DESIRED')
 AND COL_LENGTH(N'dbo.RanLifeAI',N'UserNum') IS NOT NULL
 AND COL_LENGTH(N'dbo.RanLifeAI',N'ChaNum') IS NOT NULL
 AND COL_LENGTH(N'dbo.RanLifeAI',N'Enabled') IS NOT NULL
 AND COL_LENGTH(N'dbo.RanLifeAI',N'LifecycleState') IS NOT NULL
BEGIN TRY
 EXEC(N'INSERT #RLAuditDesired
 SELECT UserNum,ChaNum,DesiredMode,DesiredActive,DesiredMapMain,DesiredMapSub,
 DesiredRadius,DesiredFieldServerID,DesiredChannel,DesiredRevision,Enabled,LifecycleState
 FROM dbo.RanLifeAI WHERE UserNum BETWEEN 20000 AND 20499;');
END TRY
BEGIN CATCH
 INSERT #RLAuditIssues VALUES('BLOCK','READ_DESIRED_FAILED',NULL,NULL,ERROR_MESSAGE());
END CATCH;

IF NOT EXISTS(SELECT 1 FROM #RLAuditIssues WHERE CheckCode='SCHEMA_AGENT_CHAR')
BEGIN TRY
 EXEC(N'INSERT #RLAuditChars
 SELECT C.UserNum,C.ChaNum,C.ChaName,CONVERT(varchar(33),C.ChaName),
 SUBSTRING(CONVERT(varbinary(8000),CONVERT(varchar(33),C.ChaName)),1,32),
 C.ChaDeleted,C.ChaLevel,C.ChaSchool,C.SGNum,C.ChaClass,C.ChaStartMap,C.ChaSaveMap,C.ChaGuSecede
 FROM dbo.ChaInfo AS C WHERE C.UserNum BETWEEN 20000 AND 20499
 OR EXISTS(SELECT 1 FROM #RLAuditAI AS R WHERE R.ChaNum=C.ChaNum);');
 SET @CharLoaded=1;
END TRY
BEGIN CATCH
 INSERT #RLAuditIssues VALUES('BLOCK','READ_CHARACTERS_FAILED',NULL,NULL,ERROR_MESSAGE());
END CATCH;

/* Exact row scopes of the two production readers. Do not discard bad inactive
   desired rows or out-of-range identity rows before checking them. */
SELECT TOP (500) * INTO #RLAuditIdentityRead FROM #RLAuditAI
WHERE Enabled=1 AND ChaNum IS NOT NULL AND LifecycleState IN(1,2) ORDER BY UserNum;
SELECT * INTO #RLAuditDesiredRead FROM #RLAuditDesired
WHERE ChaNum IS NOT NULL AND LifecycleState IN(1,2,3);

INSERT #RLAuditIssues
SELECT 'BLOCK','IDENTITY_READER_INVALID_ROW',UserNum,ChaNum,
 N'One of the TOP 500 identity-reader rows has an invalid reserved ID, character ID, template or empty name.'
FROM #RLAuditIdentityRead
WHERE UserNum NOT BETWEEN 20000 AND 20499 OR ChaNum<>UserNum
 OR TemplateChaNum<0 OR AIAnsi IS NULL OR DATALENGTH(AIAnsi)=0;

INSERT #RLAuditIssues
SELECT 'BLOCK','DESIRED_READER_INVALID_ROW',UserNum,ChaNum,
 N'This row can invalidate the entire desired-state snapshot, including when inactive.'
FROM #RLAuditDesiredRead
WHERE ChaNum<>UserNum OR Revision<0 OR ModeID NOT BETWEEN 0 AND 3
 OR MapMain NOT BETWEEN 0 AND 65534 OR MapSub NOT BETWEEN 0 AND 65534
 OR Radius<0 OR FieldID<0 OR ChannelID<0
 OR (ModeID=0 AND (Active<>0 OR Radius<>0 OR MapMain<>0 OR MapSub<>0 OR FieldID<>0 OR ChannelID<>0))
 OR (ModeID<>0 AND (FieldID>=10 OR ChannelID>=10))
 OR (ModeID=1 AND (UserNum NOT BETWEEN 20050 AND 20499 OR Radius NOT BETWEEN 50 AND 300))
 OR (ModeID=2 AND (UserNum NOT BETWEEN 20000 AND 20024 OR MapMain<>22 OR MapSub<>0 OR Radius<>0))
 OR (ModeID=3 AND (UserNum NOT BETWEEN 20025 AND 20049 OR MapMain<>22 OR MapSub<>0 OR Radius<>0));

INSERT #RLAuditIssues
SELECT 'BLOCK','ACTIVE_ZERO_REVISION',UserNum,ChaNum,
 N'The SQL reader accepts zero, but the admission scheduler requires a positive revision.'
FROM #RLAuditDesiredRead WHERE Active=1 AND Enabled=1 AND LifecycleState IN(1,2)
 AND ModeID<>0 AND Revision=0;
INSERT #RLAuditIssues
SELECT 'WARN','ACTIVE_BUT_NOT_ELIGIBLE',UserNum,ChaNum,N'Assignment is active but Enabled/Lifecycle/ChaNum does not qualify for admission.'
FROM #RLAuditDesired WHERE Active=1 AND (Enabled<>1 OR LifecycleState NOT IN(1,2) OR ChaNum IS NULL);
INSERT #RLAuditIssues
SELECT 'BLOCK','AGENT_GAEA_CAPACITY',UserNum,ChaNum,N'AI ordinal exceeds the reserve calculated from the supplied AgentMaxClient.'
FROM #RLAuditDesiredRead WHERE Active=1 AND Enabled=1 AND LifecycleState IN(1,2)
 AND UserNum-20000>=@Reserve;

/* Name validation: Thai/high ANSI bytes are allowed. Compare bytes, not SQL
   text equality (which ignores trailing spaces). SQL conversion approximates
   the ODBC ANSI path; it cannot certify the host driver/code page. */
SELECT TOP (33) ROW_NUMBER() OVER(ORDER BY A.n,B.n) AS ByteNo INTO #RLAuditBytes
FROM (VALUES(0),(1),(2),(3),(4),(5)) AS A(n)
CROSS JOIN (VALUES(0),(1),(2),(3),(4),(5)) AS B(n);
INSERT #RLAuditIssues
SELECT 'BLOCK','VIRTUAL_IDENTITY_NAME',R.UserNum,R.ChaNum,N'Empty/edge-space/control-byte name can fail virtual-session identity validation.'
FROM #RLAuditIdentityRead AS R
WHERE DATALENGTH(R.NameBytes)=0 OR CONVERT(int,SUBSTRING(R.NameBytes,1,1))=32
 OR CONVERT(int,SUBSTRING(R.NameBytes,DATALENGTH(R.NameBytes),1))=32 OR EXISTS
 (SELECT 1 FROM #RLAuditBytes AS B WHERE B.ByteNo<=DATALENGTH(R.NameBytes)
  AND (CONVERT(int,SUBSTRING(R.NameBytes,CONVERT(int,B.ByteNo),1))<32
       OR CONVERT(int,SUBSTRING(R.NameBytes,CONVERT(int,B.ByteNo),1))=127));
INSERT #RLAuditIssues
SELECT 'WARN','NAME_ANSI_TRUNCATION',UserNum,ChaNum,N'Name exceeds the runtime 32-byte capacity after database ANSI conversion.'
FROM #RLAuditIdentityRead WHERE DATALENGTH(CONVERT(varchar(8000),AIName))>32;
INSERT #RLAuditIssues
SELECT 'WARN','NAME_ANSI_CONVERSION',UserNum,ChaNum,N'Unicode name loses characters during database ANSI conversion; review driver/code page.'
FROM #RLAuditIdentityRead
WHERE CONVERT(varbinary(8000),AIName)<>
 CONVERT(varbinary(8000),CONVERT(nvarchar(4000),CONVERT(varchar(8000),AIName)));
/* Fold only ASCII A-Z, preserving every Thai/high byte exactly. */
CREATE TABLE #RLAuditNameFold(UserNum int,NameBytes varbinary(32),FoldedBytes varbinary(32));
INSERT #RLAuditNameFold SELECT UserNum,NameBytes,0x FROM #RLAuditIdentityRead;
SET @ByteNo=1;
WHILE @ByteNo<=32
BEGIN
 UPDATE #RLAuditNameFold SET FoldedBytes=FoldedBytes+
  CONVERT(binary(1),CASE WHEN CONVERT(int,SUBSTRING(NameBytes,@ByteNo,1)) BETWEEN 65 AND 90
   THEN CONVERT(int,SUBSTRING(NameBytes,@ByteNo,1))+32
   ELSE CONVERT(int,SUBSTRING(NameBytes,@ByteNo,1)) END)
 WHERE DATALENGTH(NameBytes)>=@ByteNo;
 SET @ByteNo=@ByteNo+1;
END;
INSERT #RLAuditIssues
SELECT 'BLOCK','DUPLICATE_RUNTIME_NAME',MIN(UserNum),NULL,N'Multiple eligible identities collide after the runtime ASCII-only case fold.'
FROM #RLAuditNameFold GROUP BY FoldedBytes,DATALENGTH(FoldedBytes) HAVING COUNT(*)>1;
INSERT #RLAuditIssues
SELECT 'BLOCK','DUPLICATE_USER',UserNum,NULL,N'Duplicate registry UserNum.'
FROM #RLAuditAI GROUP BY UserNum HAVING COUNT(*)>1;
INSERT #RLAuditIssues
SELECT 'BLOCK','DUPLICATE_CHARACTER',NULL,ChaNum,N'Multiple registry rows refer to the same non-null ChaNum.'
FROM #RLAuditAI WHERE ChaNum IS NOT NULL GROUP BY ChaNum HAVING COUNT(*)>1;

IF @CharLoaded=1
BEGIN
 INSERT #RLAuditIssues
 SELECT 'BLOCK','CHARACTER_NOT_OWNED',R.UserNum,R.ChaNum,N'ChaInfo does not contain the exact UserNum/ChaNum owner pair.'
 FROM #RLAuditIdentityRead AS R
 WHERE NOT EXISTS(SELECT 1 FROM #RLAuditChars AS C WHERE C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum);
 INSERT #RLAuditIssues
 SELECT 'BLOCK','AGENT_NAME_MISMATCH',R.UserNum,R.ChaNum,
 N'AIName=['+ISNULL(R.AIName,N'NULL')+N'] ChaName=['+ISNULL(C.ChaName,N'NULL')+N']; first 32 ANSI bytes differ.'
 FROM #RLAuditIdentityRead AS R JOIN #RLAuditChars AS C ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum
 WHERE C.NameBytes IS NULL OR DATALENGTH(R.NameBytes)<>DATALENGTH(C.NameBytes) OR R.NameBytes<>C.NameBytes;
 INSERT #RLAuditIssues
 SELECT 'WARN','CHARACTER_DELETED',R.UserNum,R.ChaNum,N'Registry refers to a deleted character; review assignment. This is not checked by Agent shadow creation itself.'
 FROM #RLAuditIdentityRead AS R JOIN #RLAuditChars AS C ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum
 WHERE C.Deleted<>0;
 INSERT #RLAuditIssues
 SELECT 'WARN','NOVICE_SCHOOL_MAP',R.UserNum,R.ChaNum,N'Level-1 hunter is assigned to a different school map.'
 FROM #RLAuditDesiredRead AS R JOIN #RLAuditChars AS C ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum
 WHERE R.Active=1 AND R.ModeID=1 AND C.LevelNum<=1 AND R.MapSub=0
 AND ((R.MapMain=2 AND C.SchoolNum<>0) OR (R.MapMain=5 AND C.SchoolNum<>1) OR (R.MapMain=8 AND C.SchoolNum<>2));
END;

INSERT #RLAuditIssues
SELECT 'BLOCK','READY_WITH_LEASE',UserNum,ChaNum,N'Lifecycle 1 lease acquisition requires all lease fields to be NULL.'
FROM #RLAuditIdentityRead WHERE LifecycleState=1 AND (HasLease=1 OR LeaseField IS NOT NULL OR LeaseUntil IS NOT NULL);
INSERT #RLAuditIssues
SELECT 'BLOCK','ACTIVE_LEASE_WITHOUT_EXPIRY',UserNum,ChaNum,N'Lifecycle 2 with NULL expiry cannot satisfy expired-lease recovery.'
FROM #RLAuditIdentityRead WHERE LifecycleState=2 AND LeaseUntil IS NULL;
INSERT #RLAuditIssues
SELECT 'WARN','LEASE_STILL_VALID',UserNum,ChaNum,N'Lease has not expired: may be a normal live owner or an older running process. Do not clear it blindly.'
FROM #RLAuditIdentityRead WHERE LifecycleState=2 AND LeaseUntil>=@Now;
INSERT #RLAuditIssues
SELECT 'WARN','LEASE_PARTIAL_SHAPE',UserNum,ChaNum,N'Lease token/field/expiry are only partially populated.'
FROM #RLAuditAI WHERE (HasLease=1 OR LeaseField IS NOT NULL OR LeaseUntil IS NOT NULL)
 AND (HasLease=0 OR LeaseField IS NULL OR LeaseUntil IS NULL);
INSERT #RLAuditIssues
SELECT 'WARN','LAST_RECORDED_ERROR',UserNum,ChaNum,LastError
FROM #RLAuditAI WHERE LastError IS NOT NULL AND LEN(LastError)>0;
INSERT #RLAuditIssues
SELECT 'WARN','MAP_MAIN_ZERO_REVIEW',UserNum,ChaNum,N'Map main=0 with nonzero submap. Review ordering against real maplist; not automatically invalid.'
FROM #RLAuditDesiredRead WHERE Active=1 AND MapMain=0 AND MapSub<>0;
INSERT #RLAuditIssues
SELECT 'WARN','CONSTRAINT_DISABLED_OR_UNTRUSTED',NULL,NULL,C.name
FROM sys.check_constraints AS C WHERE C.parent_object_id=OBJECT_ID(N'dbo.RanLifeAI',N'U')
 AND (C.is_disabled=1 OR C.is_not_trusted=1);
INSERT #RLAuditIssues
SELECT 'WARN','STORAGE_PROC_MISSING',NULL,NULL,P.ProcedureName+N': storage helper is missing; do not execute or replace it from this audit.'
FROM (VALUES(N'GetInvenCount'),(N'MakeUserInven')) AS P(ProcedureName)
WHERE OBJECT_ID(N'dbo.'+P.ProcedureName,N'P') IS NULL;

/* Final reports: start with summary and issue counts, not a wide raw table. */
SELECT CASE WHEN EXISTS(SELECT 1 FROM #RLAuditIssues WHERE Severity='BLOCK')
 THEN N'SQL_BLOCKERS_FOUND'
 WHEN EXISTS(SELECT 1 FROM #RLAuditIssues WHERE Severity='WARN')
 THEN N'SQL_WARNINGS_REVIEW_NOT_RUNTIME_PASS'
 ELSE N'NO_CHECKED_SQL_BLOCKER_NOT_RUNTIME_PASS' END AS AuditResult,
 CONVERT(nvarchar(128),SERVERPROPERTY('ServerName')) AS SqlServer,DB_NAME() AS SelectedGameDatabase,
 CONVERT(nvarchar(128),DATABASEPROPERTYEX(DB_NAME(),'Collation')) AS DatabaseCollation,
 @Now AS CheckedAt,@AgentMaxClient AS SuppliedAgentMaxClient,@Reserve AS CalculatedAIReserve,
 (SELECT COUNT(*) FROM #RLAuditAI) AS RegistryRows,
 (SELECT COUNT(*) FROM #RLAuditDesired WHERE Active=1) AS DesiredActiveRows,
 (SELECT COUNT(*) FROM #RLAuditIssues WHERE Severity='BLOCK') AS BlockingFindings,
 (SELECT COUNT(*) FROM #RLAuditIssues WHERE Severity='WARN') AS ReviewFindings;

SELECT Severity,CheckCode,COUNT(*) AS FindingCount FROM #RLAuditIssues
GROUP BY Severity,CheckCode ORDER BY Severity,CheckCode;

SELECT ModeID,CASE ModeID WHEN 0 THEN 'unassigned' WHEN 1 THEN 'hunt' WHEN 2 THEN 'shop' WHEN 3 THEN 'afk' ELSE 'invalid' END AS RoleName,
 Active,MapMain,MapSub,FieldID,ChannelID,COUNT(*) AS AssignedCount,
 SUM(CASE WHEN Enabled=1 AND LifecycleState IN(1,2) THEN 1 ELSE 0 END) AS EligibleStateCount,
 MIN(Revision) AS MinRevision,MAX(Revision) AS MaxRevision
FROM #RLAuditDesired GROUP BY ModeID,Active,MapMain,MapSub,FieldID,ChannelID
ORDER BY Active DESC,ModeID,MapMain,MapSub;

SELECT TOP (1000) Severity,CheckCode,UserNum,ChaNum,Detail FROM #RLAuditIssues
ORDER BY Severity,CheckCode,UserNum;

SELECT R.UserNum,R.ChaNum,R.ModeID,R.MapMain,R.MapSub,R.FieldID,R.ChannelID,R.Revision,
 A.AIName,C.ChaName,
 CASE WHEN @CharLoaded=0 THEN 'CHARACTER_READ_SKIPPED'
      WHEN C.ChaNum IS NULL THEN 'CHARACTER_NOT_OWNED'
      WHEN DATALENGTH(A.NameBytes)=DATALENGTH(C.NameBytes) AND A.NameBytes=C.NameBytes THEN 'ANSI32_MATCH_DATABASE_CONVERSION'
      ELSE 'NAME_MISMATCH' END AS NameCheck,
 A.LifecycleState,A.HasLease,A.LeaseField,A.LeaseUntil,A.LastSavedAt
FROM #RLAuditDesired AS R LEFT JOIN #RLAuditAI AS A ON A.UserNum=R.UserNum AND A.ChaNum=R.ChaNum
LEFT JOIN #RLAuditChars AS C ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum
WHERE R.Active=1 ORDER BY R.ModeID,R.UserNum;

SELECT S.ScopeName,S.TableName,S.ColumnName,TYPE_NAME(S.ExpectedType) AS ExpectedType,
 S.ExpectedBytes,S.ExpectedNullable,TYPE_NAME(C.system_type_id) AS ActualType,
 C.max_length AS ActualBytes,C.is_nullable AS ActualNullable
FROM #RLAuditSchema AS S
LEFT JOIN sys.columns AS C ON C.object_id=OBJECT_ID(N'dbo.'+S.TableName,N'U') AND C.name=S.ColumnName
WHERE C.column_id IS NULL OR (S.ExpectedType IS NOT NULL AND C.system_type_id<>S.ExpectedType)
 OR (S.ExpectedBytes IS NOT NULL AND C.max_length<>S.ExpectedBytes)
 OR (S.ExpectedNullable IS NOT NULL AND C.is_nullable<>S.ExpectedNullable)
ORDER BY S.ScopeName,S.ColumnName;

SELECT I.name,I.is_unique,I.is_primary_key,I.is_disabled,I.has_filter,I.filter_definition
FROM sys.indexes AS I WHERE I.object_id=OBJECT_ID(N'dbo.RanLifeAI',N'U') AND I.index_id>0;
SELECT O.name AS StorageProcedure,P.parameter_id,P.name AS ParameterName,
 TYPE_NAME(P.system_type_id) AS ParameterType,P.max_length,P.is_output
FROM sys.objects AS O LEFT JOIN sys.parameters AS P ON P.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'GetInvenCount',N'MakeUserInven')
ORDER BY O.name,P.parameter_id;
SELECT N'END_READ_ONLY_AI_AUDIT' AS ReportEnd,
 N'No user data changed. No lease released. Runtime maplist/CFG/Field/Agent/driver are NOT certified by SQL.' AS ScopeLimit;
SET LOCK_TIMEOUT -1;
