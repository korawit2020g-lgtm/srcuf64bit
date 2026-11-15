/* READ ONLY: run in the account database used by ServerAgent (normally RanUser).
   Does not display or change any password value. */
SET NOCOUNT ON;

SELECT DB_NAME() AS SelectedDatabase,
       CONVERT(sysname,DATABASEPROPERTYEX(DB_NAME(),N'Status')) AS DatabaseStatus;

IF DB_NAME() IN (N'master',N'model',N'msdb',N'tempdb')
BEGIN
    RAISERROR('Select the ServerAgent/User account database (normally RanUser).',16,1);
    RETURN;
END;

SELECT o.name,o.type_desc,o.create_date,o.modify_date
FROM sys.objects AS o
WHERE o.object_id=OBJECT_ID(N'dbo.sp_UserCheckPass');

SELECT p.parameter_id,p.name,TYPE_NAME(p.system_type_id) AS DataType,
       p.max_length,p.is_output
FROM sys.parameters AS p
WHERE p.object_id=OBJECT_ID(N'dbo.sp_UserCheckPass')
ORDER BY p.parameter_id;

SELECT c.name,TYPE_NAME(c.system_type_id) AS DataType,c.max_length,c.is_nullable
FROM sys.columns AS c
WHERE c.object_id=OBJECT_ID(N'dbo.UserInfo') AND c.name IN(N'UserNum',N'UserID',N'UserSA')
ORDER BY c.column_id;

DECLARE @ProcedureOK bit=0,@ColumnsOK bit=0;
IF OBJECT_ID(N'dbo.sp_UserCheckPass',N'P') IS NOT NULL SET @ProcedureOK=1;
IF OBJECT_ID(N'dbo.UserInfo',N'U') IS NOT NULL
 AND COL_LENGTH(N'dbo.UserInfo',N'UserNum') IS NOT NULL
 AND COL_LENGTH(N'dbo.UserInfo',N'UserSA') IS NOT NULL SET @ColumnsOK=1;

IF @ColumnsOK=1
    EXEC(N'SELECT COUNT_BIG(*) AS AccountRows,
                 SUM(CASE WHEN UserSA IS NULL OR DATALENGTH(UserSA)=0 THEN 1 ELSE 0 END) AS MissingSecondPasswordRows
          FROM dbo.UserInfo WITH(READCOMMITTEDLOCK);');

SELECT CASE
 WHEN DB_NAME()<>N'RanUser' THEN N'REVIEW_AGENT_ACCOUNT_DATABASE_NAME'
 WHEN @ProcedureOK=0 THEN N'FAIL_SP_USERCHECKPASS_MISSING'
 WHEN @ColumnsOK=0 THEN N'FAIL_USERINFO_SECOND_PASSWORD_SCHEMA'
 ELSE N'PASS_SECOND_PASSWORD_PREREQUISITES'
 END AS AuditResult;

