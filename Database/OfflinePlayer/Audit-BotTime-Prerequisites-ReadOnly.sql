/* READ ONLY: canonical UserDB Bot-time prerequisite metadata.
   No account rows, balances, procedure calls or data changes.
   Presence/type checks do not replace a live Bot/offline/login test. */
USE [RanUser];
SET NOCOUNT ON;
SELECT DB_NAME() AS SelectedAccountDatabase;
SELECT E.ObjectName,O.type_desc AS ObjectType,
 CASE WHEN O.object_id IS NULL THEN N'MISSING' ELSE N'PRESENT_REVIEW_SCHEMA' END AS ObjectStatus
FROM (
 SELECT N'BotAccountTime' AS ObjectName UNION ALL SELECT N'sp_BotAccountTime' UNION ALL
 SELECT N'BotPremiumTime' UNION ALL SELECT N'sp_BotPremiumTime' UNION ALL
 SELECT N'OfflineBotDebitReceipt' UNION ALL SELECT N'sp_OfflineBotDebit'
) AS E LEFT JOIN sys.objects AS O ON O.schema_id=SCHEMA_ID(N'dbo') AND O.name=E.ObjectName
ORDER BY E.ObjectName;
SELECT O.name AS ObjectName,C.column_id,C.name AS ColumnName,
 TYPE_NAME(C.system_type_id) AS DataType,C.max_length,C.is_nullable
FROM sys.objects AS O INNER JOIN sys.columns AS C ON C.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'BotAccountTime',N'BotPremiumTime',N'OfflineBotDebitReceipt')
ORDER BY O.name,C.column_id;
SELECT O.name AS ProcedureName,P.parameter_id,P.name AS ParameterName,
 TYPE_NAME(P.system_type_id) AS DataType,P.max_length,P.is_output
FROM sys.procedures AS O INNER JOIN sys.parameters AS P ON P.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'sp_BotAccountTime',N'sp_BotPremiumTime',N'sp_OfflineBotDebit')
ORDER BY O.name,P.parameter_id;
SELECT O.name AS TableName,I.name AS IndexName,I.is_primary_key,I.is_unique
FROM sys.tables AS O INNER JOIN sys.indexes AS I ON I.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'BotAccountTime',N'BotPremiumTime') AND I.is_primary_key=1
ORDER BY O.name;
SELECT CASE WHEN OBJECT_ID(N'dbo.BotAccountTime',N'U') IS NULL
 OR OBJECT_ID(N'dbo.sp_BotAccountTime',N'P') IS NULL
 OR OBJECT_ID(N'dbo.BotPremiumTime',N'U') IS NULL
 OR OBJECT_ID(N'dbo.sp_BotPremiumTime',N'P') IS NULL
 OR OBJECT_ID(N'dbo.OfflineBotDebitReceipt',N'U') IS NULL
 OR OBJECT_ID(N'dbo.sp_OfflineBotDebit',N'P') IS NULL
 THEN N'MISSING_BOT_TIME_COMPONENTS_DO_NOT_ENABLE_OFFLINE_BOT'
 ELSE N'BOT_TIME_METADATA_PRESENT_SERVER_TEST_REQUIRED' END AS AuditResult;
