/* READ ONLY. Select the game database (normally RanGame1). No NOLOCK: committed intent only. */
SET NOCOUNT ON;
IF DB_NAME() IN (N'master',N'model',N'msdb',N'tempdb')
BEGIN
    RAISERROR('Select the game database first.',16,1);
    RETURN;
END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL
BEGIN
    RAISERROR('dbo.RanLifeAI is missing.',16,1);
    RETURN;
END;

SELECT name,TYPE_NAME(system_type_id) AS DataType,is_nullable,
       OBJECT_DEFINITION(default_object_id) AS DefaultDefinition
FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND name LIKE N'Desired%'
ORDER BY column_id;
IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeAI') AND
 ((name=N'DesiredMode' AND system_type_id=48 AND is_nullable=0) OR
  (name=N'DesiredActive' AND system_type_id=104 AND is_nullable=0) OR
  (name IN(N'DesiredFieldServerID',N'DesiredChannel',N'DesiredMapMain',N'DesiredMapSub',N'DesiredRadius')
    AND system_type_id=56 AND is_nullable=0) OR
  (name=N'DesiredRevision' AND system_type_id=127 AND is_nullable=0) OR
  (name=N'DesiredUpdatedAt' AND system_type_id=61)))<>9
BEGIN
    SELECT N'FAIL_DESIRED_SCHEMA_MISSING_OR_TYPES' AS AuditResult;
    RETURN;
END;

EXEC(N'SELECT DesiredMode,
 CASE DesiredMode WHEN 0 THEN ''unassigned'' WHEN 1 THEN ''hunt'' WHEN 2 THEN ''shop'' ELSE ''afk'' END AS Role,
 DesiredActive,DesiredFieldServerID,DesiredChannel,DesiredMapMain,DesiredMapSub,DesiredRadius,
 COUNT(*) AS RegistryRows,
 SUM(CASE WHEN DesiredActive=1 AND Enabled=1 AND ChaNum=UserNum AND LifecycleState IN(1,2) THEN 1 ELSE 0 END) AS EffectiveActive,
 MIN(UserNum) AS FirstUserNum,MAX(UserNum) AS LastUserNum,
 MIN(DesiredRevision) AS MinRevision,MAX(DesiredRevision) AS MaxRevision
 FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK)
 GROUP BY DesiredMode,DesiredActive,DesiredFieldServerID,DesiredChannel,DesiredMapMain,DesiredMapSub,DesiredRadius
 ORDER BY DesiredMode,DesiredMapMain,DesiredMapSub,DesiredChannel;

 DECLARE @Invalid int;
 SELECT @Invalid=COUNT(*) FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK)
 WHERE DesiredRevision<0 OR DesiredMode NOT BETWEEN 0 AND 3
 OR DesiredFieldServerID NOT BETWEEN 0 AND 9 OR DesiredChannel NOT BETWEEN 0 AND 9
 OR DesiredMapMain NOT BETWEEN 0 AND 65534 OR DesiredMapSub NOT BETWEEN 0 AND 65534
 OR (DesiredMode=0 AND (DesiredActive<>0 OR DesiredFieldServerID<>0 OR DesiredChannel<>0
     OR DesiredMapMain<>0 OR DesiredMapSub<>0 OR DesiredRadius<>0))
 OR (DesiredMode<>0 AND (ChaNum IS NULL OR ChaNum<>UserNum))
 OR (DesiredMode=1 AND (UserNum NOT BETWEEN 20050 AND 20499 OR DesiredRadius NOT BETWEEN 50 AND 300))
 OR (DesiredMode=2 AND (UserNum NOT BETWEEN 20000 AND 20024 OR DesiredMapMain<>22 OR DesiredMapSub<>0 OR DesiredRadius<>0))
 OR (DesiredMode=3 AND (UserNum NOT BETWEEN 20025 AND 20049 OR DesiredMapMain<>22 OR DesiredMapSub<>0 OR DesiredRadius<>0));
 SELECT @Invalid AS InvalidDesiredRows,
 CASE WHEN @Invalid=0 THEN ''PASS_DESIRED_CONFIG'' ELSE ''FAIL_INVALID_DESIRED_CONFIG'' END AS AuditResult;

 SELECT UserNum,ChaNum,Enabled,LifecycleState,DesiredMode,DesiredActive,
 DesiredFieldServerID,DesiredChannel,DesiredMapMain,DesiredMapSub,DesiredRadius,DesiredRevision,
 DesiredUpdatedAt,LeaseFieldServerID,LeaseUntil
 FROM dbo.RanLifeAI WITH(READCOMMITTEDLOCK)
 WHERE DesiredActive=1 ORDER BY DesiredMode,DesiredMapMain,DesiredMapSub,UserNum;');

SELECT name,is_disabled,is_not_trusted,definition FROM sys.check_constraints
WHERE parent_object_id=OBJECT_ID(N'dbo.RanLifeAI') AND name=N'CK_RanLifeAI_DesiredState';
