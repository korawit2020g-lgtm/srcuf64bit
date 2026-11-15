/* READ ONLY. Select RanUser (or the configured Agent ACCOUNT database).
   Do NOT use RanGame1. No account rows, credentials or balances are selected. */
SET NOCOUNT ON;
SELECT DB_NAME() AS SelectedDatabase,
 OBJECT_ID(N'dbo.UserInfo',N'U') AS UserInfo,
 OBJECT_ID(N'dbo.user_verify',N'P') AS NativeLogin,
 OBJECT_ID(N'dbo.user_logout',N'P') AS CanonicalLogout,
 OBJECT_ID(N'dbo.BotAccountTime',N'U') AS ExistingBotBudget;
SELECT O.name AS ProcedureName,P.parameter_id,P.name AS ParameterName,
 TYPE_NAME(P.system_type_id) AS DataType,P.max_length,P.is_output
FROM sys.procedures AS O INNER JOIN sys.parameters AS P ON P.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'user_verify',N'user_logout')
ORDER BY O.name,P.parameter_id;
SELECT OBJECT_DEFINITION(OBJECT_ID(N'dbo.user_logout',N'P')) AS ReviewUserLogoutBody;
SELECT CASE WHEN DB_NAME() IN(N'master',N'model',N'msdb',N'tempdb')
 OR OBJECT_ID(N'dbo.UserInfo',N'U') IS NULL OR OBJECT_ID(N'dbo.user_verify',N'P') IS NULL
 OR OBJECT_ID(N'dbo.user_logout',N'P') IS NULL OR OBJECT_ID(N'dbo.BotAccountTime',N'U') IS NULL
 THEN N'FAIL_WRONG_DATABASE_OR_MISSING_PREREQUISITE'
 ELSE N'PREFLIGHT_METADATA_PRESENT_REVIEW_LOGOUT_BODY_BEFORE_MIGRATION' END AS PreflightResult;
