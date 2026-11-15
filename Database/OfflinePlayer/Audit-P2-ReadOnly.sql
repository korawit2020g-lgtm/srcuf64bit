/* READ ONLY metadata audit. No account/password rows, authentication calls,
   balances, sessions, logout calls, debit calls, or database writes.
   Metadata presence never proves legacy user_logout body/transactions safe. */
SET NOCOUNT ON;
SELECT DB_NAME() AS UserDatabase,
 OBJECT_ID(N'dbo.OfflinePlayerSessions',N'U') AS SessionJournal,
 OBJECT_ID(N'dbo.OfflineBotDebitReceipt',N'U') AS DebitReceipts,
 OBJECT_ID(N'dbo.BotAccountTime',N'U') AS CanonicalBotBalance;
SELECT O.name AS ObjectName,C.column_id,C.name AS ColumnName,TYPE_NAME(C.system_type_id) AS DataType,
 C.max_length,C.is_nullable
FROM sys.objects AS O INNER JOIN sys.columns AS C ON C.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'OfflinePlayerSessions',N'OfflineBotDebitReceipt',N'BotAccountTime')
ORDER BY O.name,C.column_id;
SELECT O.name AS ProcedureName,P.parameter_id,P.name,TYPE_NAME(P.system_type_id) AS DataType,
 P.max_length,P.is_output
FROM sys.procedures AS O INNER JOIN sys.parameters AS P ON P.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'user_logout',N'sp_OfflineSessionStatus',
 N'sp_OfflineSessionStatusByLogin',N'sp_OfflineSessionStatusToken',N'sp_BeginOfflineSession',N'sp_AdvanceOfflineSession',N'sp_FinishOfflineSession',N'sp_OfflineBotDebit')
ORDER BY O.name,P.parameter_id;
SELECT O.name AS ObjectName,I.name AS IndexName,I.is_unique,I.has_filter,I.filter_definition
FROM sys.objects AS O INNER JOIN sys.indexes AS I ON I.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'OfflinePlayerSessions',N'OfflineBotDebitReceipt');
SELECT CASE WHEN OBJECT_ID(N'dbo.OfflinePlayerSessions',N'U') IS NULL
 OR OBJECT_ID(N'dbo.OfflineBotDebitReceipt',N'U') IS NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatus',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatusByLogin',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_OfflineSessionStatusToken',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_BeginOfflineSession',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_AdvanceOfflineSession',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_FinishOfflineSession',N'P') IS NULL
 OR OBJECT_ID(N'dbo.sp_OfflineBotDebit',N'P') IS NULL
 THEN N'MISSING_COMPONENTS_DO_NOT_ENABLE_OFFLINE'
 ELSE N'METADATA_PRESENT_BODY_SIGNATURE_SERVER_TEST_AND_CRASH_RECONCILIATION_REVIEW_REQUIRED'
 END AS AuditResult;
