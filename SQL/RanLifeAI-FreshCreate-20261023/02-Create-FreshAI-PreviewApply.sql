/* FRESH LEVEL-1 AI CREATION -- PREPARED ONLY, NOT RUN BY CODEX.
   SQL Server 2008+. Select RanGame1. Run the native export SQL first in the
   SAME SSMS connection; it creates #RLRepairFresh with 500 initialized profiles.
   These are new level-1 characters, NOT a recovery of missing levels/items.
   Names and all registry roles/maps/desired revisions remain untouched.
   This script never copies a player, updates/deletes an existing user row,
   invokes a storage procedure, disables a trigger/constraint, or reseeds.
   Apply is one transaction for all 500 characters and empty storage rows.
   Explicit identity inserts may advance the high-water mark even on rollback.
   RERUN POLICY: any existing target ID/owner/name/storage BLOCKS the entire
   run. Never adopt, overwrite, delete or merge rows to make a rerun pass.
*/
SET NOCOUNT ON;
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 5000;

DECLARE @Apply bit,@ExpectedCreateCount int,@AccountDB sysname,
 @ConfirmFreshLevelOne bit,@ConfirmMaintenanceAndBackups bit,@AllowIdentityAdvance bit;
SET @Apply=0; -- 0=preview; 1=apply only after reviewing all preview results.
SET @ExpectedCreateCount=500; -- fixed full reserved cohort; partial creation is unsupported.
SET @AccountDB=N'RanUser'; -- actual account database, on this instance.
SET @ConfirmFreshLevelOne=0; -- accepts fresh level1/default items from this release's native exporter.
SET @ConfirmMaintenanceAndBackups=0; -- cleanly stopped ALL writers; Game+Account backups verified.
SET @AllowIdentityAdvance=0; -- review future character numbering in preview first.

IF @@TRANCOUNT<>0
BEGIN RAISERROR('Run outside any existing transaction. No creation started.',16,1); RETURN; END;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1 as target. No creation started.',16,1); RETURN; END;
IF @Apply IS NULL OR @ExpectedCreateCount IS NULL OR @ExpectedCreateCount<>500
BEGIN RAISERROR('Only the complete 500-character cohort is supported.',16,1); RETURN; END;
IF @AccountDB IS NULL OR DB_ID(@AccountDB) IS NULL OR DB_ID(@AccountDB)=DB_ID()
 OR @AccountDB IN(N'master',N'model',N'msdb',N'tempdb') OR ISNULL(HAS_DBACCESS(@AccountDB),0)<>1
BEGIN RAISERROR('The actual separate account database must be accessible.',16,1); RETURN; END;
IF OBJECT_ID(N'tempdb..#RLRepairFresh') IS NULL
BEGIN
 SELECT N'NATIVE_PROFILE_EXPORT_REQUIRED' AS CreationResult,
  N'Run 01 generated native-profile SQL in this same SSMS connection. Nothing was changed.' AS Detail;
 RETURN;
END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
 OR OBJECT_ID(N'dbo.UserInven',N'U') IS NULL
BEGIN RAISERROR('Required registry/character/storage tables are missing.',16,1); RETURN; END;
IF @Apply=1 AND (ISNULL(@ConfirmFreshLevelOne,0)<>1 OR ISNULL(@ConfirmMaintenanceAndBackups,0)<>1)
BEGIN RAISERROR('Apply requires native-profile provenance and maintenance/backups confirmations.',16,1); RETURN; END;

IF OBJECT_ID(N'tempdb..#RLFreshBlock') IS NOT NULL DROP TABLE #RLFreshBlock;
IF OBJECT_ID(N'tempdb..#RLFreshColumns') IS NOT NULL DROP TABLE #RLFreshColumns;
IF OBJECT_ID(N'tempdb..#RLFreshRegistry') IS NOT NULL DROP TABLE #RLFreshRegistry;
IF OBJECT_ID(N'tempdb..#RLFreshBytes') IS NOT NULL DROP TABLE #RLFreshBytes;
CREATE TABLE #RLFreshBlock(Code varchar(80),UserNum int NULL,Detail nvarchar(1500));
CREATE TABLE #RLFreshColumns
 (ColumnName sysname COLLATE DATABASE_DEFAULT PRIMARY KEY,SourceType int,SourceBytes int,IsBlob bit);
CREATE TABLE #RLFreshRegistry
 (UserNum int,ChaNum int,AIName nvarchar(33) COLLATE DATABASE_DEFAULT,
  AnsiName varchar(33) COLLATE DATABASE_DEFAULT,NameBytes varbinary(32),
  Enabled bit,LifecycleState int,HasLease bit);

/* Complete exporter contract. No source ChaName is accepted. */
INSERT #RLFreshColumns VALUES
 (N'UserNum',56,4,0),(N'SGNum',56,4,0),(N'ChaTribe',56,4,0),(N'ChaClass',56,4,0),
 (N'ChaSchool',56,4,0),(N'ChaHair',56,4,0),(N'ChaFace',56,4,0),(N'ChaLiving',56,4,0),
 (N'ChaBright',56,4,0),(N'ChaLevel',56,4,0),(N'ChaMoney',127,8,0),
 (N'ChaDex',56,4,0),(N'ChaIntel',56,4,0),(N'ChaStrong',56,4,0),(N'ChaPower',56,4,0),
 (N'ChaSpirit',56,4,0),(N'ChaStrength',56,4,0),(N'ChaStRemain',56,4,0),
 (N'ChaAttackP',56,4,0),(N'ChaDefenseP',56,4,0),(N'ChaFightA',56,4,0),(N'ChaShootA',56,4,0),
 (N'ChaExp',127,8,0),(N'ChaSkillPoint',56,4,0),(N'ChaHP',56,4,0),(N'ChaMP',56,4,0),
 (N'ChaSP',56,4,0),(N'ChaPK',56,4,0),(N'ChaStartMap',56,4,0),(N'ChaStartGate',56,4,0),
 (N'ChaPosX',62,8,0),(N'ChaPosY',62,8,0),(N'ChaPosZ',62,8,0),
 (N'ChaHairColor',56,4,0),(N'ChaSex',56,4,0),(N'ChaReExp',127,8,0),(N'ChaScaleRange',62,8,0),
 (N'ChaCP',56,4,0),(N'ChaBadge',167,51,0),(N'ChaEquipmentLockEnable',56,4,0),
 (N'ChaEquipmentLockStatus',56,4,0),(N'ChaColorName',56,4,0),(N'ChaFeedStyle',56,4,0),
 (N'ChaSkills',165,-1,1),(N'ChaSkillSlot',165,-1,1),(N'ChaActionSlot',165,-1,1),
 (N'ChaPutOnItems',165,-1,1),(N'ChaInven',165,-1,1),(N'ChaQuest',165,-1,1),
 (N'ChaItemFood',165,-1,1),(N'ChaActivity',165,-1,1),(N'ChaCodex',165,-1,1);

DECLARE @SQL nvarchar(max),@Accounts nvarchar(258),@ColumnList nvarchar(max),@SelectList nvarchar(max),
 @NullPredicate nvarchar(max),@BlobPredicate nvarchar(max),@DefaultZero nvarchar(4000),
 @PlanCount int,@SeedCount int,@InsertedCharacters int,@InsertedStorage int,
 @IdentityBefore bigint,@IdentityOn bit,@LockCount bigint,@FullAccountObject int,
 @NameType int,@NameBytes int,@NameCollation sysname;
SET @Accounts=QUOTENAME(@AccountDB);
SET @IdentityOn=0;

/* All references to potentially absent columns below are dynamic and gated. */
INSERT #RLFreshBlock
SELECT 'NATIVE_EXPORT_SCHEMA',NULL,E.ColumnName+N': missing or wrong native-export type/size.'
FROM #RLFreshColumns E LEFT JOIN tempdb.sys.columns C
 ON C.object_id=OBJECT_ID(N'tempdb..#RLRepairFresh') AND C.name COLLATE DATABASE_DEFAULT=E.ColumnName
WHERE C.column_id IS NULL OR C.system_type_id<>E.SourceType OR C.max_length<>E.SourceBytes
 OR C.is_computed=1 OR C.is_identity=1;
IF EXISTS(SELECT 1 FROM tempdb.sys.columns C WHERE C.object_id=OBJECT_ID(N'tempdb..#RLRepairFresh')
 AND NOT EXISTS(SELECT 1 FROM #RLFreshColumns E WHERE E.ColumnName=C.name COLLATE DATABASE_DEFAULT))
 INSERT #RLFreshBlock VALUES('UNEXPECTED_NATIVE_EXPORT_COLUMN',NULL,N'Only the exact trusted exporter schema is supported.');

INSERT #RLFreshBlock
SELECT 'TARGET_REQUIRED_COLUMN',NULL,R.T+N'.'+R.C
FROM (VALUES
 (N'RanLifeAI',N'UserNum'),(N'RanLifeAI',N'ChaNum'),(N'RanLifeAI',N'AIName'),
 (N'RanLifeAI',N'Enabled'),(N'RanLifeAI',N'LifecycleState'),
 (N'RanLifeAI',N'LeaseToken'),(N'RanLifeAI',N'LeaseUntil'),(N'RanLifeAI',N'LeaseFieldServerID'),
 (N'ChaInfo',N'ChaNum'),(N'ChaInfo',N'ChaName'),(N'ChaInfo',N'ChaDeleted'),(N'ChaInfo',N'GuNum'),
 (N'UserInven',N'UserNum'),(N'UserInven',N'SGNum'),(N'UserInven',N'UserMoney'),(N'UserInven',N'UserInven')) R(T,C)
WHERE COL_LENGTH(N'dbo.'+R.T,R.C) IS NULL;
INSERT #RLFreshBlock
SELECT 'TARGET_PROFILE_COLUMN',NULL,E.ColumnName+N': missing, generated, identity or incompatible target type.'
FROM #RLFreshColumns E LEFT JOIN sys.columns C
 ON C.object_id=OBJECT_ID(N'dbo.ChaInfo') AND C.name=E.ColumnName
WHERE C.column_id IS NULL OR C.is_computed=1 OR C.is_identity=1 OR C.system_type_id=189
 OR (E.IsBlob=1 AND C.system_type_id NOT IN(34,165))
 OR (E.SourceType IN(56,127) AND C.system_type_id NOT IN(48,52,56,127,104,106,108))
 OR (E.SourceType=62 AND C.system_type_id NOT IN(59,62,106,108))
 OR (E.SourceType=167 AND C.system_type_id NOT IN(167,175,231,239));
IF ISNULL(COLUMNPROPERTY(OBJECT_ID(N'dbo.ChaInfo'),N'ChaNum','IsIdentity'),0)<>1
 OR ISNULL(CONVERT(bigint,IDENT_INCR(N'dbo.ChaInfo')),0)<>1
 INSERT #RLFreshBlock VALUES('CHARACTER_IDENTITY_UNSUPPORTED',NULL,N'Need ChaNum IDENTITY with increment 1. No reseed is performed.');
IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.UserInven') AND is_identity=1)
 INSERT #RLFreshBlock VALUES('STORAGE_IDENTITY_UNSUPPORTED',NULL,N'Unexpected UserInven identity requires separate review.');
IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.ChaInfo') AND name=N'ChaName'
 AND (system_type_id NOT IN(167,175,231,239) OR is_computed=1 OR is_identity=1
  OR (max_length<>-1 AND max_length<CASE WHEN system_type_id IN(231,239) THEN 66 ELSE 33 END)))
 INSERT #RLFreshBlock VALUES('CHARACTER_NAME_STORAGE_UNSUPPORTED',NULL,N'Character name must support the canonical ANSI/Unicode name capacity.');

/* Omitted required fields must have their own defaults; never fill them with
   copied player values or invented zero blobs. Known zero defaults are strict. */
INSERT #RLFreshBlock
SELECT 'OMITTED_REQUIRED_COLUMN_NO_DEFAULT',NULL,T.name+N'.'+C.name
FROM sys.tables T JOIN sys.columns C ON C.object_id=T.object_id
WHERE T.schema_id=SCHEMA_ID(N'dbo') AND T.name IN(N'ChaInfo',N'UserInven')
 AND C.is_nullable=0 AND C.is_identity=0 AND C.is_computed=0 AND C.system_type_id<>189
 AND C.default_object_id=0
 AND NOT (T.name=N'ChaInfo' AND (C.name IN(N'ChaNum',N'ChaName')
  OR EXISTS(SELECT 1 FROM #RLFreshColumns E WHERE E.ColumnName=C.name)))
 AND NOT (T.name=N'UserInven' AND C.name IN(N'UserNum',N'SGNum',N'UserMoney',N'UserInven'));
INSERT #RLFreshBlock
SELECT 'NONZERO_CHARACTER_SAFETY_DEFAULT',NULL,C.name+N': requires literal zero default for a fresh unowned/undeleted character.'
FROM sys.columns C LEFT JOIN sys.default_constraints D ON D.object_id=C.default_object_id
WHERE C.object_id=OBJECT_ID(N'dbo.ChaInfo') AND C.name IN(N'ChaDeleted',N'GuNum')
 AND ISNULL(REPLACE(REPLACE(REPLACE(D.definition,N'(',N''),N')',N''),N' ',N''),N'')<>N'0';
INSERT #RLFreshBlock
SELECT 'SEQUENCE_DEFAULT_REQUIRES_REVIEW',NULL,T.name+N'.'+C.name
FROM sys.tables T JOIN sys.columns C ON C.object_id=T.object_id
JOIN sys.default_constraints D ON D.object_id=C.default_object_id
WHERE T.schema_id=SCHEMA_ID(N'dbo') AND T.name IN(N'ChaInfo',N'UserInven')
 AND UPPER(D.definition) LIKE N'%NEXT%VALUE%';
INSERT #RLFreshBlock
SELECT 'ENABLED_TRIGGER_REQUIRES_REVIEW',NULL,T.name FROM sys.triggers T
WHERE T.parent_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven')) AND T.is_disabled=0;
INSERT #RLFreshBlock
SELECT 'INCOMING_FOREIGN_KEY_REQUIRES_REVIEW',NULL,F.name FROM sys.foreign_keys F
WHERE F.referenced_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'));
IF EXISTS(SELECT 1 FROM sys.check_constraints
 WHERE parent_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'))
 AND (is_disabled=1 OR is_not_trusted=1))
 INSERT #RLFreshBlock VALUES('TARGET_CONSTRAINT_REVIEW_REQUIRED',NULL,N'Disabled/untrusted target checks require review.');
IF EXISTS(SELECT 1 FROM sys.columns C WHERE C.object_id=OBJECT_ID(N'dbo.UserInven')
 AND ((C.name IN(N'UserNum',N'SGNum') AND (C.system_type_id<>56 OR C.is_computed=1))
 OR (C.name=N'UserMoney' AND (C.system_type_id NOT IN(56,127,106,108) OR C.is_computed=1))
 OR (C.name=N'UserInven' AND (C.system_type_id NOT IN(34,165) OR C.is_computed=1))))
 INSERT #RLFreshBlock VALUES('STORAGE_COLUMNS_UNSUPPORTED',NULL,N'Unsupported fresh storage types or generated columns.');

/* Stop after a partial/incompatible schema: dynamic data reads must not hide
   metadata failures or accidentally run a shortened insert. */
IF EXISTS(SELECT 1 FROM #RLFreshBlock)
BEGIN
 SELECT N'BLOCKED_SCHEMA_NO_DATA_WRITTEN' AS CreationResult;
 SELECT Code,UserNum,Detail FROM #RLFreshBlock ORDER BY Code,UserNum;
 RETURN;
END;

BEGIN TRY
 IF @Apply=1
 BEGIN
  BEGIN TRANSACTION;
  EXEC sys.sp_executesql N'SELECT @N=COUNT_BIG(*) FROM dbo.RanLifeAI WITH(TABLOCKX,HOLDLOCK);
   SELECT @N=COUNT_BIG(*) FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK);
   SELECT @N=COUNT_BIG(*) FROM dbo.UserInven WITH(TABLOCKX,HOLDLOCK);',N'@N bigint OUTPUT',@LockCount OUTPUT;
 END;
 EXEC(N'INSERT #RLFreshRegistry
  SELECT UserNum,ChaNum,AIName,CONVERT(varchar(33),AIName),
   SUBSTRING(CONVERT(varbinary(8000),CONVERT(varchar(33),AIName)),1,32),Enabled,LifecycleState,
   CASE WHEN LeaseToken IS NOT NULL OR LeaseUntil IS NOT NULL OR LeaseFieldServerID IS NOT NULL THEN 1 ELSE 0 END
  FROM dbo.RanLifeAI WHERE UserNum BETWEEN 20000 AND 20499;');
 SELECT @PlanCount=COUNT(*) FROM #RLFreshRegistry;
 IF @PlanCount<>500 OR (SELECT COUNT(DISTINCT UserNum) FROM #RLFreshRegistry)<>500
  INSERT #RLFreshBlock VALUES('REGISTRY_NOT_EXACT_500',NULL,N'Need every unique reserved ID 20000 through 20499.');
 INSERT #RLFreshBlock
 SELECT 'REGISTRY_NOT_READY_STOPPED_AUTO_AI',UserNum,N'Registry must retain exact IDs, enabled READY state, and no lease. Nothing is reset automatically.'
 FROM #RLFreshRegistry WHERE ChaNum IS NULL OR ChaNum<>UserNum OR Enabled<>1 OR LifecycleState<>1 OR HasLease<>0;
 IF EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND name=N'TemplateChaNum')
  EXEC(N'INSERT #RLFreshBlock SELECT ''NON_AUTOMATIC_PROFILE'',UserNum,N''Only TemplateChaNum=0 automatic profiles may be regenerated.''
   FROM dbo.RanLifeAI WHERE UserNum BETWEEN 20000 AND 20499 AND (TemplateChaNum IS NULL OR TemplateChaNum<>0);');
 ELSE INSERT #RLFreshBlock VALUES('TEMPLATE_MARKER_MISSING',NULL,N'Cannot prove canonical automatic-profile registry provenance.');

 EXEC sys.sp_executesql N'SELECT @N=COUNT(*) FROM #RLRepairFresh;',N'@N int OUTPUT',@SeedCount OUTPUT;
 IF @SeedCount<>500
  INSERT #RLFreshBlock VALUES('NATIVE_EXPORT_NOT_500',NULL,N'The export must contain exactly 500 rows.');
 EXEC(N'INSERT #RLFreshBlock SELECT ''NATIVE_ID_RANGE_OR_DUPLICATE'',UserNum,N''Export identity is duplicated/outside reserved range.''
  FROM #RLRepairFresh GROUP BY UserNum HAVING COUNT(*)<>1 OR UserNum NOT BETWEEN 20000 AND 20499;');
 SELECT @NullPredicate=STUFF((SELECT N' OR S.'+QUOTENAME(ColumnName)+N' IS NULL'
  FROM #RLFreshColumns ORDER BY ColumnName FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,4,N'');
 SET @SQL=N'INSERT #RLFreshBlock SELECT ''NATIVE_NULL_VALUE'',S.UserNum,N''Native profile contains a NULL field.''
  FROM #RLRepairFresh S WHERE '+@NullPredicate+N';';
 EXEC sys.sp_executesql @SQL;
 EXEC(N'INSERT #RLFreshBlock SELECT ''NOT_FRESH_LEVEL1_DEFAULTS'',UserNum,N''Need SG0, level1, nonnegative native starting money, zero experience/PK, deterministic class/school/sex, full resources and positive scale.''
  FROM #RLRepairFresh WHERE SGNum<>0 OR ChaLevel<>1 OR ChaMoney<0 OR ChaExp<>0 OR ChaReExp<>0 OR ChaPK<>0
   OR ChaSchool<>(UserNum-20000)%3
   OR ChaClass<>CASE ((UserNum-20000)/3)%8 WHEN 0 THEN 1 WHEN 1 THEN 64 WHEN 2 THEN 2 WHEN 3 THEN 128
    WHEN 4 THEN 256 WHEN 5 THEN 4 WHEN 6 THEN 512 ELSE 8 END
   OR ChaSex<>CASE WHEN ChaClass IN(1,2,256,512) THEN 1 ELSE 0 END
   OR ChaStartMap<>2+ChaSchool*3 OR ChaStartGate<0
   OR ChaHP<=0 OR (ChaHP & 65535)=0 OR (ChaHP & 65535)<>((ChaHP/65536) & 65535)
   OR ChaMP<=0 OR (ChaMP & 65535)=0 OR (ChaMP & 65535)<>((ChaMP/65536) & 65535)
   OR ChaSP<=0 OR (ChaSP & 65535)=0 OR (ChaSP & 65535)<>((ChaSP/65536) & 65535)
   OR ChaScaleRange NOT BETWEEN 0.1 AND 10.0;
  INSERT #RLFreshBlock SELECT ''NATIVE_PROFILE_ID_MISSING'',R.UserNum,N''Registry has no exact native profile row.''
  FROM #RLFreshRegistry R WHERE NOT EXISTS(SELECT 1 FROM #RLRepairFresh S WHERE S.UserNum=R.UserNum);');
 SELECT @BlobPredicate=STUFF((SELECT N' OR ISNULL(DATALENGTH(S.'+QUOTENAME(ColumnName)+N'),0)=0'
  FROM #RLFreshColumns WHERE IsBlob=1 ORDER BY ColumnName FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,4,N'');
 SET @SQL=N'INSERT #RLFreshBlock SELECT ''EMPTY_NATIVE_CHARACTER_BLOB'',S.UserNum,N''Every character blob must come from native serialization and be nonempty.''
  FROM #RLRepairFresh S WHERE '+@BlobPredicate+N';';
 EXEC sys.sp_executesql @SQL;

 /* Byte-bound names must survive ANSI storage without truncation or loss. */
 SELECT TOP (32) ROW_NUMBER() OVER(ORDER BY A.n,B.n) AS N INTO #RLFreshBytes
 FROM (VALUES(0),(1),(2),(3),(4),(5)) A(n) CROSS JOIN (VALUES(0),(1),(2),(3),(4),(5)) B(n);
 INSERT #RLFreshBlock
 SELECT 'REGISTRY_NAME_NOT_NATIVE_SAFE',R.UserNum,N'Name must round-trip through ANSI in at most 32 bytes, with no edge spaces, quotes or control bytes.'
 FROM #RLFreshRegistry R WHERE R.AIName IS NULL OR DATALENGTH(R.AnsiName) NOT BETWEEN 1 AND 32
  OR DATALENGTH(CONVERT(varchar(8000),R.AIName))>32
  OR CONVERT(varbinary(8000),R.AIName)<>CONVERT(varbinary(8000),CONVERT(nvarchar(33),R.AnsiName))
  OR SUBSTRING(R.NameBytes,1,1)=0x20 OR SUBSTRING(R.NameBytes,DATALENGTH(R.NameBytes),1)=0x20
  OR EXISTS(SELECT 1 FROM #RLFreshBytes B WHERE B.N<=DATALENGTH(R.NameBytes)
   AND (CONVERT(int,SUBSTRING(R.NameBytes,CONVERT(int,B.N),1))<32
    OR CONVERT(int,SUBSTRING(R.NameBytes,CONVERT(int,B.N),1)) IN(39,127)));
 IF EXISTS(SELECT 1 FROM #RLFreshRegistry GROUP BY AIName HAVING COUNT(*)>1)
  INSERT #RLFreshBlock VALUES('DUPLICATE_REGISTRY_NAME',NULL,N'Registry names are not unique under target database comparison.');
 ;WITH FoldedNames AS
 (
  SELECT UserNum,NameBytes,DATALENGTH(NameBytes) AS ByteCount,0 AS ByteNo,CONVERT(varbinary(32),0x) AS Folded
  FROM #RLFreshRegistry
  UNION ALL
  SELECT UserNum,NameBytes,ByteCount,ByteNo+1,
   CONVERT(varbinary(32),Folded+CASE
    WHEN CONVERT(int,SUBSTRING(NameBytes,ByteNo+1,1)) BETWEEN 65 AND 90
    THEN CONVERT(binary(1),CONVERT(int,SUBSTRING(NameBytes,ByteNo+1,1))+32)
    ELSE SUBSTRING(NameBytes,ByteNo+1,1) END)
  FROM FoldedNames WHERE ByteNo<ByteCount
 )
 INSERT #RLFreshBlock
 SELECT 'DUPLICATE_ASCII_FOLDED_NAME',MIN(UserNum),N'Native virtual sessions reject names differing only by ASCII letter case.'
 FROM FoldedNames WHERE ByteNo=ByteCount GROUP BY Folded HAVING COUNT(*)>1
 OPTION(MAXRECURSION 32);

 EXEC(N'INSERT #RLFreshBlock SELECT ''TARGET_CHARACTER_ID_EXISTS'',R.UserNum,N''Existing target ChaNum is preserved, even if it looks like an AI.''
  FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE C.ChaNum=R.UserNum);
  INSERT #RLFreshBlock SELECT ''TARGET_CHARACTER_OWNER_EXISTS'',R.UserNum,N''An existing character uses this UserNum. No owner change/adoption is allowed.''
  FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE C.UserNum=R.UserNum);
  INSERT #RLFreshBlock SELECT ''TARGET_NAME_EXISTS'',R.UserNum,N''An existing character has this name. No rename or name-based adoption is allowed.''
  FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE CONVERT(nvarchar(4000),C.ChaName) COLLATE DATABASE_DEFAULT=R.AIName COLLATE DATABASE_DEFAULT);
  INSERT #RLFreshBlock SELECT ''TARGET_STORAGE_EXISTS'',R.UserNum,N''Existing storage is preserved. No merge or reset is allowed.''
  FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM dbo.UserInven U WHERE U.UserNum=R.UserNum);');

 SET @SQL=N'IF OBJECT_ID(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''U'') IS NULL
  OR COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''UserNum'') IS NULL
  OR COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''UserLoginState'') IS NULL
  RAISERROR(''Account safety table/columns are missing or inaccessible.'',16,1);';
 EXEC sys.sp_executesql @SQL;
 IF @Apply=1
 BEGIN
  SET @SQL=N'SELECT @N=COUNT_BIG(*) FROM '+@Accounts+N'.dbo.UserInfo WITH(TABLOCKX,HOLDLOCK);';
  EXEC sys.sp_executesql @SQL,N'@N bigint OUTPUT',@LockCount OUTPUT;
 END;
 SET @SQL=N'INSERT #RLFreshBlock SELECT ''REAL_ACCOUNT_ID_COLLISION'',R.UserNum,N''An account occupies the reserved AI UserNum. It will never be overwritten.''
  FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.UserInfo U WHERE U.UserNum=R.UserNum);';
 EXEC sys.sp_executesql @SQL;
 IF @Apply=1
 BEGIN
  SET @SQL=N'IF EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.UserInfo WHERE ISNULL(UserLoginState,1)<>0)
   RAISERROR(''Account sessions are not cleanly stopped. Do not reset login states using this script.'',16,1);';
  EXEC sys.sp_executesql @SQL;
 END;
 SET @SQL=N'SELECT @Object=OBJECT_ID(N'''+REPLACE(@Accounts+N'.dbo.FullUserInfo',N'''',N'''''')+N''');';
 EXEC sys.sp_executesql @SQL,N'@Object int OUTPUT',@FullAccountObject OUTPUT;
 IF @FullAccountObject IS NOT NULL
 BEGIN
  SET @SQL=N'IF COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.FullUserInfo',N'''',N'''''')+N''',N''UserNum'') IS NULL
   RAISERROR(''FullUserInfo exists but its account identity cannot be checked.'',16,1);';
  EXEC sys.sp_executesql @SQL;
  IF @Apply=1
  BEGIN
   SET @SQL=N'SELECT @N=COUNT_BIG(*) FROM '+@Accounts+N'.dbo.FullUserInfo WITH(TABLOCKX,HOLDLOCK);';
   EXEC sys.sp_executesql @SQL,N'@N bigint OUTPUT',@LockCount OUTPUT;
  END;
  SET @SQL=N'INSERT #RLFreshBlock SELECT ''FULL_ACCOUNT_ID_COLLISION'',R.UserNum,N''A full account record occupies this reserved identity.''
   FROM #RLFreshRegistry R WHERE EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.FullUserInfo U WHERE U.UserNum=R.UserNum);';
  EXEC sys.sp_executesql @SQL;
 END;

 SET @IdentityBefore=CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'));
 IF @IdentityBefore IS NULL
  INSERT #RLFreshBlock VALUES('IDENTITY_HIGH_WATER_UNKNOWN',NULL,N'Cannot determine current character numbering.');
 IF @IdentityBefore<20499 AND ISNULL(@AllowIdentityAdvance,0)<>1
  INSERT #RLFreshBlock VALUES('IDENTITY_ADVANCE_REQUIRES_APPROVAL',NULL,N'Explicit inserts would advance future character numbering to at least 20499. No reseed is used.');

 SELECT CASE WHEN EXISTS(SELECT 1 FROM #RLFreshBlock) THEN N'BLOCKED_NO_DATA_WRITTEN'
  WHEN @Apply=0 THEN N'PREVIEW_READY_NO_DATA_WRITTEN' ELSE N'VALIDATED_APPLY_PENDING' END AS CreationResult,
  DB_NAME() AS TargetGameDatabase,@AccountDB AS AccountDatabase,@Apply AS ApplyRequested,
  @PlanCount AS RegistryCount,@SeedCount AS NativeProfileCount,
  @IdentityBefore AS IdentityBefore,
  CASE WHEN @IdentityBefore<20499 THEN 20499 ELSE @IdentityBefore END AS ExpectedIdentityHighWater,
  (SELECT COUNT(*) FROM #RLFreshBlock) AS BlockingFindings;
 SELECT Code,UserNum,Detail FROM #RLFreshBlock ORDER BY Code,UserNum;
 EXEC(N'SELECT R.UserNum,R.ChaNum,R.AIName,S.ChaLevel,S.ChaSchool,S.ChaClass,S.ChaSex,
  S.ChaStartMap,DATALENGTH(S.ChaInven) AS NativeInventoryBytes
  FROM #RLFreshRegistry R JOIN #RLRepairFresh S ON S.UserNum=R.UserNum ORDER BY R.UserNum;');
 IF COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMode') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredActive') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMapMain') IS NOT NULL
  AND COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMapSub') IS NOT NULL
  EXEC(N'SELECT N''REVIEW_LEVEL1_SCHOOL_MAP_NO_ASSIGNMENT_CHANGED'' AS ReviewResult,
   R.UserNum,R.AIName,S.ChaSchool,R.DesiredMapMain,R.DesiredMapSub
   FROM dbo.RanLifeAI R JOIN #RLRepairFresh S ON S.UserNum=R.UserNum
   WHERE R.DesiredActive=1 AND R.DesiredMode=1 AND R.DesiredMapSub=0
    AND ((R.DesiredMapMain=2 AND S.ChaSchool<>0) OR (R.DesiredMapMain=5 AND S.ChaSchool<>1)
     OR (R.DesiredMapMain=8 AND S.ChaSchool<>2));');
 IF EXISTS(SELECT 1 FROM #RLFreshBlock) RAISERROR('Fresh AI creation is blocked. No user table was written.',16,1);
 IF @Apply=0
 BEGIN
  SELECT N'PREVIEW_ONLY_NO_CHARACTERS_CREATED' AS CreationResult;
  SET LOCK_TIMEOUT -1;
  RETURN;
 END;

 SELECT @ColumnList=N'[ChaNum],[ChaName]'+(SELECT N','+QUOTENAME(ColumnName)
  FROM #RLFreshColumns ORDER BY ColumnName FOR XML PATH(''),TYPE).value('.','nvarchar(max)');
 SELECT @SelectList=N'R.UserNum,R.AIName'+(SELECT N',S.'+QUOTENAME(ColumnName)
  FROM #RLFreshColumns ORDER BY ColumnName FOR XML PATH(''),TYPE).value('.','nvarchar(max)');
 SET IDENTITY_INSERT dbo.ChaInfo ON;
 SET @IdentityOn=1;
 SET @SQL=N'INSERT dbo.ChaInfo('+@ColumnList+N') SELECT '+@SelectList+N'
  FROM #RLFreshRegistry R JOIN #RLRepairFresh S ON S.UserNum=R.UserNum
  WHERE R.UserNum BETWEEN 20000 AND 20499 AND R.ChaNum=R.UserNum;
  SET @N=@@ROWCOUNT;';
 EXEC sys.sp_executesql @SQL,N'@N int OUTPUT',@InsertedCharacters OUTPUT;
 SET IDENTITY_INSERT dbo.ChaInfo OFF;
 SET @IdentityOn=0;
 IF @InsertedCharacters<>500 RAISERROR('Character insert count differs from 500. Rolling back all rows.',16,1);
 EXEC sys.sp_executesql N'INSERT dbo.UserInven(UserNum,SGNum,UserMoney,UserInven)
  SELECT UserNum,0,0,0x FROM #RLFreshRegistry;
  SET @N=@@ROWCOUNT;',N'@N int OUTPUT',@InsertedStorage OUTPUT;
 IF @InsertedStorage<>500 RAISERROR('Storage insert count differs from 500. Rolling back all rows.',16,1);
 EXEC(N'IF EXISTS(SELECT 1 FROM #RLFreshRegistry R WHERE NOT EXISTS
  (SELECT 1 FROM dbo.ChaInfo C WHERE C.ChaNum=R.UserNum AND C.UserNum=R.UserNum
   AND C.SGNum=0 AND C.ChaLevel=1 AND C.ChaDeleted=0 AND C.GuNum=0
   AND DATALENGTH(CONVERT(nvarchar(4000),C.ChaName))=DATALENGTH(R.AIName)
   AND CONVERT(varbinary(8000),CONVERT(nvarchar(4000),C.ChaName))=CONVERT(varbinary(8000),R.AIName)))
   RAISERROR(''Post-insert character identity/default/name check failed.'',16,1);
  IF EXISTS(SELECT 1 FROM #RLFreshRegistry R WHERE NOT EXISTS
  (SELECT 1 FROM dbo.UserInven U WHERE U.UserNum=R.UserNum AND U.SGNum=0 AND U.UserMoney=0 AND DATALENGTH(U.UserInven)=0))
   RAISERROR(''Post-insert empty storage check failed.'',16,1);');
 COMMIT TRANSACTION;
 SELECT N'PASS_FRESH_AI_CREATED_500' AS CreationResult,@InsertedCharacters AS CreatedLevel1Characters,
  @InsertedStorage AS CreatedEmptyStorageRows,
  N'Registry names/groups/maps/revisions unchanged. No existing player row updated/deleted. Run the AI audit before restarting.' AS Detail;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
 IF @IdentityOn=1
 BEGIN TRY SET IDENTITY_INSERT dbo.ChaInfo OFF; END TRY BEGIN CATCH END CATCH;
 DECLARE @Error nvarchar(2048);
 SET @Error=ERROR_MESSAGE();
 SELECT N'NOT_COMMITTED_REVIEW_ERROR' AS CreationResult,@Error AS Detail,
  N'No existing row was overwritten. If identity insertion was attempted, a high-water gap can survive rollback; never reseed blindly.' AS IdentityCaution;
 RAISERROR('%s',16,1,@Error);
END CATCH;
SET LOCK_TIMEOUT -1;
