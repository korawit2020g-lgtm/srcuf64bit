/* PREPARED REPAIR, NOT EXECUTED BY CODEX. SQL Server 2008+.
   Target: select RanGame1. Source: a separate, READ_ONLY restored full backup
   containing the original RanLifeAI + ChaInfo + UserInven, on this SQL instance.
   DEFAULT IS PREVIEW. Never run an old identity/provisioning migration instead.
   INSERTS missing, proven AI only. NO UPDATE/DELETE/re-ID/adoption/reseed.
   Wrong-owner rows, existing storage, enabled triggers and incoming foreign
   keys stop the repair. They need an individually reviewed repair instead.
   Before apply: cleanly stop Session/Login/Agent/all Fields/creation tools;
   take full target Game+Account backups and review the preview/results.
*/
SET NOCOUNT ON;
SET XACT_ABORT ON;

/* EDIT THESE VALUES ONLY AFTER REVIEW. Names are examples, not auto-created DBs. */
DECLARE @SourceGameDB sysname,@AccountDB sysname,@Apply bit,@ExpectedRestoreCount int,
 @ConfirmTrustedBackup bit,@ConfirmMaintenanceAndBackups bit,@AllowIdentityAdvance bit;
SET @SourceGameDB=NULL; -- e.g. N'RanGame1_AI_Backup'; never the live target.
SET @AccountDB=N'RanUser'; -- must be the actual account DB used by this server.
SET @Apply=0; -- 0=preview; 1=apply only after reviewing preview and backing up.
SET @ExpectedRestoreCount=NULL; -- set to the exact reviewed preview count before apply.
SET @ConfirmTrustedBackup=0; -- source is the original full AI backup, not a name-matched database.
SET @ConfirmMaintenanceAndBackups=0; -- all writers stopped; fresh target Game+Account backups verified.
SET @AllowIdentityAdvance=0; -- only if preview shows an IDENTITY high-water advance and you approve it.

IF @@TRANCOUNT<>0
BEGIN RAISERROR('Run outside any existing transaction. No repair started.',16,1); RETURN; END;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1 as target. No repair started.',16,1); RETURN; END;
IF @SourceGameDB IS NULL OR DB_ID(@SourceGameDB) IS NULL OR DB_ID(@SourceGameDB)=DB_ID()
 OR @SourceGameDB IN(N'master',N'model',N'msdb',N'tempdb') OR HAS_DBACCESS(@SourceGameDB)<>1
BEGIN
 SELECT N'SOURCE_BACKUP_DATABASE_REQUIRED' AS RepairResult,
 N'Set SourceGameDB to a separate restored original AI backup. Nothing was created or changed.' AS Detail;
 RETURN;
END;
IF @AccountDB IS NULL OR DB_ID(@AccountDB) IS NULL OR @AccountDB IN(N'master',N'model',N'msdb',N'tempdb')
 OR DB_ID(@AccountDB) IN(DB_ID(),DB_ID(@SourceGameDB)) OR HAS_DBACCESS(@AccountDB)<>1
BEGIN RAISERROR('Actual separate account database is required. No repair started.',16,1); RETURN; END;
IF @Apply=1 AND (@ConfirmTrustedBackup<>1 OR @ConfirmMaintenanceAndBackups<>1
 OR ISNULL(@ExpectedRestoreCount,0) NOT BETWEEN 1 AND 500)
BEGIN RAISERROR('Apply requires trusted source, maintenance/backups confirmation and exact reviewed row count.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
 OR OBJECT_ID(N'dbo.UserInven',N'U') IS NULL
BEGIN RAISERROR('Target registry/character/storage tables are missing.',16,1); RETURN; END;
IF EXISTS(SELECT 1 FROM (VALUES
 (N'RanLifeAI',N'UserNum'),(N'RanLifeAI',N'ChaNum'),(N'RanLifeAI',N'AIName'),
 (N'RanLifeAI',N'Enabled'),(N'RanLifeAI',N'LifecycleState'),
 (N'RanLifeAI',N'LeaseToken'),(N'RanLifeAI',N'LeaseUntil'),(N'RanLifeAI',N'LeaseFieldServerID'),
 (N'ChaInfo',N'ChaNum'),(N'ChaInfo',N'UserNum'),(N'ChaInfo',N'ChaName'),
 (N'ChaInfo',N'ChaDeleted'),(N'ChaInfo',N'SGNum'),(N'ChaInfo',N'GuNum'),
 (N'UserInven',N'UserNum'),(N'UserInven',N'SGNum')) AS R(T,C)
 WHERE COL_LENGTH(N'dbo.'+R.T,R.C) IS NULL)
BEGIN RAISERROR('Required target safety columns are missing.',16,1); RETURN; END;
IF COLUMNPROPERTY(OBJECT_ID(N'dbo.ChaInfo'),N'ChaNum','IsIdentity')<>1
 OR CONVERT(bigint,IDENT_INCR(N'dbo.ChaInfo'))<>1
BEGIN RAISERROR('Expected ChaInfo identity with increment 1. No reseed is performed.',16,1); RETURN; END;

IF OBJECT_ID(N'tempdb..#RLRepairBlock') IS NOT NULL DROP TABLE #RLRepairBlock;
IF OBJECT_ID(N'tempdb..#RLRepairRegistry') IS NOT NULL DROP TABLE #RLRepairRegistry;
IF OBJECT_ID(N'tempdb..#RLRepairPlan') IS NOT NULL DROP TABLE #RLRepairPlan;
IF OBJECT_ID(N'tempdb..#RLRepairSource') IS NOT NULL DROP TABLE #RLRepairSource;
IF OBJECT_ID(N'tempdb..#RLRepairColumns') IS NOT NULL DROP TABLE #RLRepairColumns;
CREATE TABLE #RLRepairBlock(Code varchar(80),UserNum int NULL,Detail nvarchar(1500));
CREATE TABLE #RLRepairRegistry(UserNum int,ChaNum int,AIName nvarchar(33),Enabled bit,
 LifecycleState int,HasLease bit);
CREATE TABLE #RLRepairPlan(UserNum int PRIMARY KEY,ChaNum int UNIQUE,AIName nvarchar(33));
CREATE TABLE #RLRepairSource(UserNum int,ChaNum int,RegistryName nvarchar(33),CharName nvarchar(4000),
 SGNum int,GuNum int,Deleted int,StorageRows int);
CREATE TABLE #RLRepairColumns(SideName char(1),TableName sysname,ColumnName sysname,
 ColumnID int,TypeID int,MaxBytes int,NumPrecision int,NumScale int,
 Nullable bit,IdentityColumn bit,ComputedColumn bit,CollationName sysname NULL);

DECLARE @SQL nvarchar(max),@Source nvarchar(258),@Accounts nvarchar(258),
 @CharColumns nvarchar(max),@StorageColumns nvarchar(max),@CharSelect nvarchar(max),@StorageSelect nvarchar(max),
 @PlanCount int,@InsertedChars int,@InsertedStorage int,@CurrentIdentity bigint,@MaxRestoreID int,
 @IdentityOn bit,@LockCount bigint,@SourceReadOnly bit,@FullAccountPresent bit;
SET @Source=QUOTENAME(@SourceGameDB);
SET @Accounts=QUOTENAME(@AccountDB);
SET @IdentityOn=0;
SET @SourceReadOnly=CASE WHEN CONVERT(nvarchar(60),DATABASEPROPERTYEX(@SourceGameDB,'Updateability'))=N'READ_ONLY' THEN 1 ELSE 0 END;

BEGIN TRY
 IF @Apply=1 BEGIN TRANSACTION;
 /* Apply takes locks only during maintenance. Preview does not take exclusive table locks. */
 IF @Apply=1
 BEGIN
  EXEC sys.sp_executesql N'SELECT @N=COUNT_BIG(*) FROM dbo.RanLifeAI WITH(TABLOCKX,HOLDLOCK);',N'@N bigint OUTPUT',@LockCount OUTPUT;
 END;
 /* Literal data reads are compiled only after the target safety schema check. */
 EXEC(N'INSERT #RLRepairRegistry
 SELECT UserNum,ChaNum,AIName,Enabled,LifecycleState,
 CASE WHEN LeaseToken IS NOT NULL OR LeaseFieldServerID IS NOT NULL OR LeaseUntil IS NOT NULL THEN 1 ELSE 0 END
 FROM dbo.RanLifeAI WHERE UserNum BETWEEN 20000 AND 20499;');
 INSERT #RLRepairBlock SELECT 'TARGET_NOT_QUIESCENT',UserNum,N'AI lease/lifecycle is not safely stopped; never clear it automatically.'
 FROM #RLRepairRegistry WHERE HasLease=1 OR LifecycleState=2;
 INSERT #RLRepairBlock SELECT 'REGISTRY_IDS_NOT_CANONICAL',UserNum,N'This repair cannot re-ID characters or change registry ownership.'
 FROM #RLRepairRegistry WHERE ChaNum IS NULL OR ChaNum<>UserNum OR ChaNum NOT BETWEEN 20000 AND 20499;

 SET @SQL=N'INSERT #RLRepairColumns
 SELECT N''S'',T.name,C.name,C.column_id,C.system_type_id,C.max_length,C.precision,C.scale,
 C.is_nullable,C.is_identity,C.is_computed,C.collation_name
 FROM '+@Source+N'.sys.tables T JOIN '+@Source+N'.sys.schemas S ON S.schema_id=T.schema_id
 JOIN '+@Source+N'.sys.columns C ON C.object_id=T.object_id
 WHERE S.name=N''dbo'' AND T.name IN(N''RanLifeAI'',N''ChaInfo'',N''UserInven'');';
 EXEC sys.sp_executesql @SQL;
 INSERT #RLRepairColumns
 SELECT N'T',T.name,C.name,C.column_id,C.system_type_id,C.max_length,C.precision,C.scale,
 C.is_nullable,C.is_identity,C.is_computed,C.collation_name
 FROM sys.tables T JOIN sys.schemas S ON S.schema_id=T.schema_id
 JOIN sys.columns C ON C.object_id=T.object_id
 WHERE S.name=N'dbo' AND T.name IN(N'ChaInfo',N'UserInven');

 INSERT #RLRepairBlock
 SELECT 'SOURCE_SAFETY_COLUMN_MISSING',NULL,R.T+N'.'+R.C
 FROM (VALUES(N'RanLifeAI',N'UserNum'),(N'RanLifeAI',N'ChaNum'),(N'RanLifeAI',N'AIName'),
 (N'ChaInfo',N'UserNum'),(N'ChaInfo',N'ChaNum'),(N'ChaInfo',N'ChaName'),
 (N'ChaInfo',N'ChaDeleted'),(N'ChaInfo',N'SGNum'),(N'ChaInfo',N'GuNum'),
 (N'UserInven',N'UserNum'),(N'UserInven',N'SGNum')) R(T,C)
 WHERE NOT EXISTS(SELECT 1 FROM #RLRepairColumns C WHERE C.SideName='S' AND C.TableName=R.T AND C.ColumnName=R.C);
 IF @SourceReadOnly<>1 INSERT #RLRepairBlock VALUES('SOURCE_NOT_READ_ONLY',NULL,N'Use a separate restored backup in READ_ONLY state. This script never changes database options.');

 /* Existing rows, including soft-deleted or wrong-owner rows, are NEVER overwritten. */
 IF @Apply=1
 BEGIN
  EXEC sys.sp_executesql N'SELECT @N=COUNT_BIG(*) FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK);
   SELECT @N=COUNT_BIG(*) FROM dbo.UserInven WITH(TABLOCKX,HOLDLOCK);',N'@N bigint OUTPUT',@LockCount OUTPUT;
 END;
 EXEC(N'INSERT #RLRepairBlock
 SELECT ''EXISTING_CHARACTER_CONFLICT'',R.UserNum,N''Expected character ID exists with different owner/name or deletion state; no adoption is allowed.''
 FROM #RLRepairRegistry R JOIN dbo.ChaInfo C ON C.ChaNum=R.ChaNum
 WHERE C.UserNum IS NULL OR C.UserNum<>R.UserNum OR C.ChaDeleted<>0 OR C.ChaName IS NULL
 OR CONVERT(varbinary(8000),CONVERT(nvarchar(4000),C.ChaName))<>CONVERT(varbinary(8000),CONVERT(nvarchar(4000),R.AIName));
 INSERT #RLRepairPlan SELECT R.UserNum,R.ChaNum,R.AIName FROM #RLRepairRegistry R
 WHERE R.Enabled=1 AND R.LifecycleState=1 AND R.ChaNum=R.UserNum
 AND R.UserNum BETWEEN 20000 AND 20499
 AND NOT EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE C.ChaNum=R.ChaNum);
 INSERT #RLRepairBlock SELECT ''OTHER_CHARACTER_USES_AI_OWNER'',P.UserNum,N''Another character already uses this UserNum; no ownership changes are allowed.''
 FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE C.UserNum=P.UserNum);
 INSERT #RLRepairBlock SELECT ''TARGET_NAME_ALREADY_USED'',P.UserNum,N''An existing character has this name; names alone never prove AI ownership.''
 FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM dbo.ChaInfo C WHERE C.ChaName COLLATE DATABASE_DEFAULT=P.AIName COLLATE DATABASE_DEFAULT);
 INSERT #RLRepairBlock SELECT ''TARGET_STORAGE_EXISTS'',P.UserNum,N''Existing storage is preserved. A merged timeline requires separate review.''
 FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM dbo.UserInven U WHERE U.UserNum=P.UserNum);');

 IF NOT EXISTS(SELECT 1 FROM #RLRepairBlock WHERE Code='SOURCE_SAFETY_COLUMN_MISSING')
 BEGIN
  SET @SQL=N'INSERT #RLRepairSource
   SELECT P.UserNum,P.ChaNum,R.AIName,C.ChaName,C.SGNum,C.GuNum,C.ChaDeleted,
   (SELECT COUNT(*) FROM '+@Source+N'.dbo.UserInven U WHERE U.UserNum=P.UserNum AND U.SGNum=0)
   FROM #RLRepairPlan P JOIN '+@Source+N'.dbo.RanLifeAI R ON R.UserNum=P.UserNum AND R.ChaNum=P.ChaNum
   JOIN '+@Source+N'.dbo.ChaInfo C ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum
   WHERE CONVERT(varbinary(8000),CONVERT(nvarchar(4000),R.AIName))=CONVERT(varbinary(8000),CONVERT(nvarchar(4000),P.AIName));';
  EXEC sys.sp_executesql @SQL;
  SET @SQL=N'INSERT #RLRepairBlock SELECT ''SOURCE_OTHER_STORAGE_GROUP'',P.UserNum,N''Original storage has other/NULL server-group rows; no merging is allowed.''
   FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM '+@Source+N'.dbo.UserInven U WHERE U.UserNum=P.UserNum AND (U.SGNum<>0 OR U.SGNum IS NULL));';
  EXEC sys.sp_executesql @SQL;
 END;
 INSERT #RLRepairBlock SELECT 'SOURCE_AI_NOT_PROVEN',P.UserNum,N'Original source registry and exact character owner/ID/name are not a unique match.'
 FROM #RLRepairPlan P WHERE (SELECT COUNT(*) FROM #RLRepairSource S WHERE S.UserNum=P.UserNum AND S.ChaNum=P.ChaNum
  AND S.Deleted=0 AND S.SGNum=0 AND S.GuNum=0
  AND CONVERT(varbinary(8000),CONVERT(nvarchar(4000),S.CharName))=CONVERT(varbinary(8000),CONVERT(nvarchar(4000),P.AIName)))<>1;
 INSERT #RLRepairBlock SELECT 'SOURCE_STORAGE_NOT_UNIQUE',S.UserNum,N'Need one original source storage row for server group 0.'
 FROM #RLRepairSource S WHERE S.StorageRows<>1;

 /* Read only account IDs. Missing/inaccessible account data means fail closed. */
 SET @SQL=N'IF OBJECT_ID(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''U'') IS NULL
  OR COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''UserNum'') IS NULL
  OR COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.UserInfo',N'''',N'''''')+N''',N''UserLoginState'') IS NULL
  RAISERROR(''Account safety table/columns missing or inaccessible.'',16,1);';
 EXEC sys.sp_executesql @SQL;
 SET @SQL=N'INSERT #RLRepairBlock SELECT ''REAL_ACCOUNT_ID_COLLISION'',P.UserNum,N''A real account uses this synthetic AI UserNum; never overwrite or adopt it.''
  FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.UserInfo U WITH(HOLDLOCK) WHERE U.UserNum=P.UserNum);';
 EXEC sys.sp_executesql @SQL;
 IF @Apply=1
 BEGIN
  SET @SQL=N'IF EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.UserInfo WITH(HOLDLOCK) WHERE UserLoginState<>0)
   RAISERROR(''Account login states are not quiescent. Cleanly stop/save all sessions; do not reset states from this script.'',16,1);';
  EXEC sys.sp_executesql @SQL;
 END;
 SET @SQL=N'SET @Present=CASE WHEN OBJECT_ID(N'''+REPLACE(@Accounts+N'.dbo.FullUserInfo',N'''',N'''''')+N''') IS NOT NULL
   AND COL_LENGTH(N'''+REPLACE(@Accounts+N'.dbo.FullUserInfo',N'''',N'''''')+N''',N''UserNum'') IS NOT NULL THEN 1 ELSE 0 END;';
 EXEC sys.sp_executesql @SQL,N'@Present bit OUTPUT',@FullAccountPresent OUTPUT;
 IF @FullAccountPresent=1
 BEGIN
  SET @SQL=N'INSERT #RLRepairBlock SELECT ''REAL_FULL_ACCOUNT_ID_COLLISION'',P.UserNum,N''A full account record uses this AI UserNum.''
   FROM #RLRepairPlan P WHERE EXISTS(SELECT 1 FROM '+@Accounts+N'.dbo.FullUserInfo U WITH(HOLDLOCK) WHERE U.UserNum=P.UserNum);';
  EXEC sys.sp_executesql @SQL;
 END;

 /* Match all writable columns both ways; preserve original inventory/skills,
    do not synthesize defaults or silently drop fields from a different build. */
 INSERT #RLRepairBlock
 SELECT 'SOURCE_TARGET_SCHEMA_DIFFERENT',NULL,T.TableName+N'.'+T.ColumnName
 FROM #RLRepairColumns T LEFT JOIN #RLRepairColumns S ON S.SideName='S' AND S.TableName=T.TableName AND S.ColumnName=T.ColumnName
 WHERE T.SideName='T' AND T.ComputedColumn=0 AND T.TypeID<>189
 AND (S.ColumnName IS NULL OR S.TypeID<>T.TypeID OR S.MaxBytes<>T.MaxBytes
  OR S.NumPrecision<>T.NumPrecision OR S.NumScale<>T.NumScale OR S.Nullable<>T.Nullable
  OR S.IdentityColumn<>T.IdentityColumn OR S.ComputedColumn<>T.ComputedColumn
  OR ISNULL(S.CollationName,N'')<>ISNULL(T.CollationName,N''));
 INSERT #RLRepairBlock
 SELECT 'SOURCE_FIELD_WOULD_BE_LOST',NULL,S.TableName+N'.'+S.ColumnName
 FROM #RLRepairColumns S WHERE S.SideName='S' AND S.TableName IN(N'ChaInfo',N'UserInven')
 AND S.ComputedColumn=0 AND S.TypeID<>189
 AND NOT EXISTS(SELECT 1 FROM #RLRepairColumns T WHERE T.SideName='T' AND T.TableName=S.TableName AND T.ColumnName=S.ColumnName);
 IF EXISTS(SELECT 1 FROM #RLRepairColumns WHERE SideName='T' AND TableName=N'UserInven' AND IdentityColumn=1)
  INSERT #RLRepairBlock VALUES('STORAGE_IDENTITY_REVIEW_REQUIRED',NULL,N'Unexpected identity column on UserInven; no seed or identity is changed.');
 INSERT #RLRepairBlock
 SELECT 'ENABLED_TRIGGER_REQUIRES_REVIEW',NULL,T.name FROM sys.triggers T
 WHERE T.parent_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven')) AND T.is_disabled=0;
 INSERT #RLRepairBlock
 SELECT 'INCOMING_FOREIGN_KEY_REQUIRES_REVIEW',NULL,F.name FROM sys.foreign_keys F
 WHERE F.referenced_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'));
 IF EXISTS(SELECT 1 FROM sys.check_constraints WHERE parent_object_id IN(OBJECT_ID(N'dbo.ChaInfo'),OBJECT_ID(N'dbo.UserInven'))
  AND (is_disabled=1 OR is_not_trusted=1))
  INSERT #RLRepairBlock VALUES('TARGET_CONSTRAINT_REVIEW_REQUIRED',NULL,N'Disabled or untrusted target checks need review. They are never disabled by this script.');

 SELECT @PlanCount=COUNT(*),@MaxRestoreID=MAX(ChaNum) FROM #RLRepairPlan;
 SET @CurrentIdentity=CONVERT(bigint,IDENT_CURRENT(N'dbo.ChaInfo'));
 IF @PlanCount=0 INSERT #RLRepairBlock VALUES('NO_MISSING_AI_PLAN',NULL,N'No eligible missing character rows; existing mismatches need a different reviewed repair.');
 IF @Apply=1 AND @PlanCount<>@ExpectedRestoreCount
  INSERT #RLRepairBlock VALUES('PLAN_COUNT_CHANGED',NULL,N'Reviewed restore count no longer matches; rerun preview.');
 IF @CurrentIdentity IS NULL INSERT #RLRepairBlock VALUES('IDENTITY_NOT_READABLE',NULL,N'Cannot determine target identity high-water mark.');
 IF @CurrentIdentity<@MaxRestoreID AND @AllowIdentityAdvance<>1
  INSERT #RLRepairBlock VALUES('IDENTITY_ADVANCE_REQUIRES_APPROVAL',NULL,N'Explicit identity inserts would advance future character numbering. Preview it first; no DBCC reseed is used.');

 SELECT CASE WHEN EXISTS(SELECT 1 FROM #RLRepairBlock) THEN N'BLOCKED_NO_DATA_WRITTEN'
  WHEN @Apply=0 THEN N'PREVIEW_READY_NO_DATA_WRITTEN' ELSE N'VALIDATED_APPLY_PENDING' END AS RepairResult,
  DB_NAME() AS TargetGameDatabase,@SourceGameDB AS SourceBackupDatabase,@AccountDB AS AccountDatabase,
  @Apply AS ApplyRequested,@PlanCount AS PlannedCharacters,@PlanCount AS PlannedStorageRows,
  @CurrentIdentity AS IdentityBefore,@MaxRestoreID AS HighestRestoredID,
  CASE WHEN @CurrentIdentity<@MaxRestoreID THEN @MaxRestoreID ELSE @CurrentIdentity END AS ExpectedIdentityHighWater,
  (SELECT COUNT(*) FROM #RLRepairBlock) AS BlockingFindings;
 SELECT Code,UserNum,Detail FROM #RLRepairBlock ORDER BY Code,UserNum;
 SELECT P.UserNum,P.ChaNum,P.AIName,S.CharName AS OriginalSourceName,S.SGNum,S.GuNum,S.StorageRows
 FROM #RLRepairPlan P LEFT JOIN #RLRepairSource S ON S.UserNum=P.UserNum AND S.ChaNum=P.ChaNum ORDER BY P.UserNum;
 IF EXISTS(SELECT 1 FROM #RLRepairBlock) RAISERROR('Repair is blocked. No user table was written.',16,1);
 IF @Apply=0
 BEGIN
  SELECT N'PREVIEW_ONLY_RUN_AUDIT_AND_REVIEW_BEFORE_APPLY' AS RepairResult;
  RETURN;
 END;

 SELECT @CharColumns=STUFF((SELECT N','+QUOTENAME(ColumnName) FROM #RLRepairColumns
  WHERE SideName='T' AND TableName=N'ChaInfo' AND ComputedColumn=0 AND TypeID<>189
  ORDER BY ColumnID FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,1,N'');
 SELECT @CharSelect=STUFF((SELECT N',C.'+QUOTENAME(ColumnName) FROM #RLRepairColumns
  WHERE SideName='T' AND TableName=N'ChaInfo' AND ComputedColumn=0 AND TypeID<>189
  ORDER BY ColumnID FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,1,N'');
 SELECT @StorageColumns=STUFF((SELECT N','+QUOTENAME(ColumnName) FROM #RLRepairColumns
  WHERE SideName='T' AND TableName=N'UserInven' AND ComputedColumn=0 AND TypeID<>189
  ORDER BY ColumnID FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,1,N'');
 SELECT @StorageSelect=STUFF((SELECT N',U.'+QUOTENAME(ColumnName) FROM #RLRepairColumns
  WHERE SideName='T' AND TableName=N'UserInven' AND ComputedColumn=0 AND TypeID<>189
  ORDER BY ColumnID FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,1,N'');
 IF NULLIF(@CharColumns,N'') IS NULL OR NULLIF(@StorageColumns,N'') IS NULL
  RAISERROR('Empty copy column list. No data inserted.',16,1);

 SET IDENTITY_INSERT dbo.ChaInfo ON;
 SET @IdentityOn=1;
 SET @SQL=N'INSERT dbo.ChaInfo('+@CharColumns+N') SELECT '+@CharSelect+N'
  FROM '+@Source+N'.dbo.ChaInfo C JOIN #RLRepairPlan P ON C.UserNum=P.UserNum AND C.ChaNum=P.ChaNum
  WHERE P.UserNum BETWEEN 20000 AND 20499 AND P.ChaNum=P.UserNum AND C.ChaDeleted=0;
  SET @N=@@ROWCOUNT;';
 EXEC sys.sp_executesql @SQL,N'@N int OUTPUT',@InsertedChars OUTPUT;
 SET IDENTITY_INSERT dbo.ChaInfo OFF;
 SET @IdentityOn=0;
 IF @InsertedChars<>@PlanCount RAISERROR('Character insert count differs; transaction will roll back.',16,1);
 SET @SQL=N'INSERT dbo.UserInven('+@StorageColumns+N') SELECT '+@StorageSelect+N'
  FROM '+@Source+N'.dbo.UserInven U JOIN #RLRepairPlan P ON U.UserNum=P.UserNum
  WHERE P.UserNum BETWEEN 20000 AND 20499 AND P.ChaNum=P.UserNum AND U.SGNum=0;
  SET @N=@@ROWCOUNT;';
 EXEC sys.sp_executesql @SQL,N'@N int OUTPUT',@InsertedStorage OUTPUT;
 IF @InsertedStorage<>@PlanCount RAISERROR('Storage insert count differs; transaction will roll back.',16,1);
 EXEC(N'IF EXISTS(SELECT 1 FROM #RLRepairPlan P WHERE NOT EXISTS
  (SELECT 1 FROM dbo.ChaInfo C WHERE C.ChaNum=P.ChaNum AND C.UserNum=P.UserNum AND C.ChaDeleted=0
   AND CONVERT(varbinary(8000),CONVERT(nvarchar(4000),C.ChaName))=CONVERT(varbinary(8000),CONVERT(nvarchar(4000),P.AIName))))
  RAISERROR(''Post-insert AI identity validation failed.'',16,1);');
 COMMIT TRANSACTION;
 SELECT N'COMMITTED_VERIFIED_MISSING_AI_ONLY' AS RepairResult,@InsertedChars AS InsertedAICharacters,
  @InsertedStorage AS InsertedAIStorage,
  N'No player row updated/deleted. Registry groups/maps/leases unchanged. Rerun audit before restarting.' AS Detail;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
 IF @IdentityOn=1
 BEGIN TRY SET IDENTITY_INSERT dbo.ChaInfo OFF; END TRY BEGIN CATCH END CATCH;
 DECLARE @Error nvarchar(2048);
 SET @Error=ERROR_MESSAGE();
 SELECT N'NOT_COMMITTED_REVIEW_ERROR' AS RepairResult,@Error AS Detail,
  N'If an explicit identity insert was attempted, an identity high-water gap can remain after rollback; never reseed blindly.' AS IdentityCaution;
 RAISERROR('%s',16,1,@Error);
END CATCH;
