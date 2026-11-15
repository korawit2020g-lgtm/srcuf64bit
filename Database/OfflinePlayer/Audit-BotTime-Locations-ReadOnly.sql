/* READ ONLY: locate legacy Bot balances before installing prerequisites.
   No table/procedure creation, balance changes, account rows or procedure calls.
   NULL object IDs are inconclusive if database/metadata access is unavailable.
   Send all result rows. Do not create an empty second balance table first. */
SET NOCOUNT ON;
SELECT DB_NAME() AS CurrentDatabase,
 HAS_PERMS_BY_NAME(NULL,NULL,N'VIEW ANY DATABASE') AS CanListAllDatabases;

SELECT D.name AS DatabaseName,D.state_desc AS DatabaseState,
 HAS_DBACCESS(D.name) AS CanAccess,
 CASE WHEN D.state=0 AND HAS_DBACCESS(D.name)=1 THEN
  OBJECT_ID(QUOTENAME(D.name)+N'.dbo.BotAccountTime',N'U') END AS BotAccountTime,
 CASE WHEN D.state=0 AND HAS_DBACCESS(D.name)=1 THEN
  OBJECT_ID(QUOTENAME(D.name)+N'.dbo.sp_BotAccountTime',N'P') END AS BotAccountTimeProcedure,
 CASE WHEN D.state=0 AND HAS_DBACCESS(D.name)=1 THEN
  OBJECT_ID(QUOTENAME(D.name)+N'.dbo.BotPremiumTime',N'U') END AS BotPremiumTime,
 CASE WHEN D.state=0 AND HAS_DBACCESS(D.name)=1 THEN
  OBJECT_ID(QUOTENAME(D.name)+N'.dbo.sp_BotPremiumTime',N'P') END AS BotPremiumTimeProcedure
FROM sys.databases AS D
WHERE D.database_id>4 AND D.source_database_id IS NULL
ORDER BY D.name;
