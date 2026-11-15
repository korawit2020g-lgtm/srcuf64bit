/* READ ONLY. SQL Server 2008 compatible.
   Run in SSMS on the instance used by Agent. No login/password is needed here.
   Searches accessible online user databases; does NOT call user_verify.
   ProcedureDefinition can be NULL when encrypted or not visible to this login.
   Zero rows does not prove the procedure is absent on another SQL instance
   or hidden by metadata permissions. No persistent or temporary objects added. */
SET NOCOUNT ON;

DECLARE @SearchSQL nvarchar(max);
SELECT @SearchSQL = STUFF(
    (SELECT N' UNION ALL SELECT N' + QUOTENAME(D.name,'''') +
        N' AS DatabaseName,
          S.name COLLATE DATABASE_DEFAULT AS SchemaName,
          P.name COLLATE DATABASE_DEFAULT AS ProcedureName,
          M.definition COLLATE DATABASE_DEFAULT AS ProcedureDefinition
          FROM ' + QUOTENAME(D.name) + N'.sys.procedures AS P
          INNER JOIN ' + QUOTENAME(D.name) + N'.sys.schemas AS S
            ON S.schema_id=P.schema_id
          LEFT JOIN ' + QUOTENAME(D.name) + N'.sys.sql_modules AS M
            ON M.object_id=P.object_id
          WHERE P.name LIKE N''%user[_]verify%'''
     FROM sys.databases AS D
     WHERE D.database_id>4 AND D.state=0 AND HAS_DBACCESS(D.name)=1
     ORDER BY D.name
     FOR XML PATH(''),TYPE).value('.','nvarchar(max)'),1,11,N'');

IF ISNULL(@SearchSQL,N'')=N''
    SELECT N'NO_ACCESSIBLE_USER_DATABASES' AS SearchResult;
ELSE
    EXEC sys.sp_executesql @SearchSQL;
