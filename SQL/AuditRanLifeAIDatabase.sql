/* Read-only RanLife AI database placement/schema audit.
   Run this in the Game database selected by ServerAgent/ServerField (normally RanGame1).
   This script does not alter data or schema. */
SET NOCOUNT ON;

SELECT DB_NAME() AS SelectedDatabase,
       CONVERT(sysname,DATABASEPROPERTYEX(DB_NAME(),N'Status')) AS DatabaseStatus,
       CONVERT(sysname,DATABASEPROPERTYEX(DB_NAME(),N'Updateability')) AS Updateability;

IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL
BEGIN
    SELECT N'FAIL_RANLIFEAI_NOT_IN_SELECTED_GAME_DB' AS AuditResult;
    RETURN;
END;

SELECT c.column_id,c.name,TYPE_NAME(c.system_type_id) AS DataType,c.max_length,
       c.is_nullable,dc.definition AS DefaultDefinition
FROM sys.columns AS c
LEFT JOIN sys.default_constraints AS dc ON dc.object_id=c.default_object_id
WHERE c.object_id=OBJECT_ID(N'dbo.RanLifeAI')
ORDER BY c.column_id;

DECLARE @Missing int=0;
SELECT @Missing=COUNT(*)
FROM (VALUES
 (N'UserNum',56,0),(N'ChaNum',56,1),(N'Enabled',104,0),(N'LifecycleState',48,0),
 (N'DesiredMode',48,0),(N'DesiredActive',104,0),(N'DesiredFieldServerID',56,0),
 (N'DesiredChannel',56,0),(N'DesiredMapMain',56,0),(N'DesiredMapSub',56,0),
 (N'DesiredRadius',56,0),(N'DesiredRevision',127,0)) AS required(name,type_id,nullable)
WHERE NOT EXISTS
 (SELECT 1 FROM sys.columns AS c WHERE c.object_id=OBJECT_ID(N'dbo.RanLifeAI')
  AND c.name=required.name AND c.system_type_id=required.type_id AND c.is_nullable=required.nullable);

SELECT required.name AS ExpectedColumn,TYPE_NAME(required.type_id) AS ExpectedType,
       required.nullable AS ExpectedNullable,c.name AS ActualColumn,
       TYPE_NAME(c.system_type_id) AS ActualType,c.is_nullable AS ActualNullable
FROM (VALUES
 (N'UserNum',56,0),(N'ChaNum',56,1),(N'Enabled',104,0),(N'LifecycleState',48,0),
 (N'DesiredMode',48,0),(N'DesiredActive',104,0),(N'DesiredFieldServerID',56,0),
 (N'DesiredChannel',56,0),(N'DesiredMapMain',56,0),(N'DesiredMapSub',56,0),
 (N'DesiredRadius',56,0),(N'DesiredRevision',127,0)) AS required(name,type_id,nullable)
LEFT JOIN sys.columns AS c ON c.object_id=OBJECT_ID(N'dbo.RanLifeAI') AND c.name=required.name
WHERE c.name IS NULL OR c.system_type_id<>required.type_id OR c.is_nullable<>required.nullable;

DECLARE @Invalid bigint=0;
IF @Missing=0
    SELECT @Invalid=COUNT_BIG(*) FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK)
    WHERE DesiredRevision<0 OR DesiredMode NOT BETWEEN 0 AND 3 OR DesiredRadius<0
       OR (DesiredActive=1 AND (Enabled=0 OR LifecycleState NOT IN(1,2)));

CREATE TABLE #Locations(DatabaseName sysname NOT NULL,ObjectName nvarchar(517) NOT NULL,RegistryRowCount bigint NULL);
DECLARE @db sysname,@sql nvarchar(max);
DECLARE databases CURSOR LOCAL FAST_FORWARD FOR
 SELECT name FROM sys.databases WHERE state=0 AND HAS_DBACCESS(name)=1;
OPEN databases; FETCH NEXT FROM databases INTO @db;
WHILE @@FETCH_STATUS=0
BEGIN
    SET @sql=N'IF OBJECT_ID(N'''+QUOTENAME(@db)+N'.dbo.RanLifeAI'',N''U'') IS NOT NULL '
      +N'INSERT #Locations SELECT N'''+REPLACE(@db,N'''',N'''''')+N''',N'''
      +REPLACE(QUOTENAME(@db)+N'.dbo.RanLifeAI',N'''',N'''''')+N''',COUNT_BIG(*) FROM '
      +QUOTENAME(@db)+N'.dbo.RanLifeAI WITH(NOLOCK);';
    BEGIN TRY EXEC sys.sp_executesql @sql; END TRY BEGIN CATCH END CATCH;
    FETCH NEXT FROM databases INTO @db;
END
CLOSE databases; DEALLOCATE databases;

SELECT * FROM #Locations ORDER BY DatabaseName;
SELECT COUNT_BIG(*) AS RegistryRows,
       SUM(CASE WHEN Enabled=1 THEN 1 ELSE 0 END) AS EnabledRows,
       SUM(CASE WHEN DesiredActive=1 THEN 1 ELSE 0 END) AS DesiredActiveRows,
       MIN(DesiredRevision) AS MinDesiredRevision,MAX(DesiredRevision) AS MaxDesiredRevision
FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK);

SELECT CASE
 WHEN @Missing<>0 THEN N'FAIL_RANLIFEAI_SCHEMA_MISSING_OR_TYPES'
 WHEN @Invalid<>0 THEN N'FAIL_RANLIFEAI_INVALID_DESIRED_ROWS'
 WHEN (SELECT COUNT(*) FROM #Locations)<>1 THEN N'FAIL_RANLIFEAI_PRESENT_IN_MULTIPLE_DATABASES'
 ELSE N'PASS_RANLIFEAI_SELECTED_DATABASE_AND_SCHEMA'
 END AS AuditResult,@Missing AS MissingOrWrongColumns,@Invalid AS InvalidDesiredRows;
