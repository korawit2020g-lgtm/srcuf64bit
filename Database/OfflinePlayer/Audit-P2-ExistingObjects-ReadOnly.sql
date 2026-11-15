/* READ ONLY diagnostics for EXISTS_REVIEW_NO_CHANGES.
   Select the Agent's ACCOUNT database. This server uses RanUser.
   No account/password/balance rows, procedure calls or database writes.
   Return ALL result sets, including the complete FinishProcedureText.
   Flags below are clues only, not proof of a correct installed procedure. */
USE [RanUser];
SET NOCOUNT ON;
IF DB_NAME()<>N'RanUser'
BEGIN RAISERROR('Select RanUser for this read-only audit.',16,1); RETURN; END;

SELECT DB_NAME() AS SelectedAccountDatabase;

SELECT E.ObjectName,O.type_desc AS ObjectType,O.create_date,O.modify_date,
 CASE WHEN O.object_id IS NULL THEN N'MISSING' ELSE N'PRESENT_REVIEW_DEFINITION' END AS ObjectStatus
FROM (
 SELECT N'UserInfo' AS ObjectName UNION ALL
 SELECT N'user_logout' UNION ALL
 SELECT N'BotAccountTime' UNION ALL
 SELECT N'OfflinePlayerSessions' UNION ALL
 SELECT N'sp_OfflineSessionStatus' UNION ALL
 SELECT N'sp_OfflineSessionStatusByLogin' UNION ALL
 SELECT N'sp_OfflineSessionStatusToken' UNION ALL
 SELECT N'sp_BeginOfflineSession' UNION ALL
 SELECT N'sp_AdvanceOfflineSession' UNION ALL
 SELECT N'sp_FinishOfflineSession' UNION ALL
 SELECT N'OfflineBotDebitReceipt' UNION ALL
 SELECT N'sp_OfflineBotDebit'
) AS E LEFT JOIN sys.objects AS O ON O.schema_id=SCHEMA_ID(N'dbo') AND O.name=E.ObjectName
ORDER BY E.ObjectName;

DECLARE @Finish nvarchar(max);
SET @Finish=OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_FinishOfflineSession',N'P'));
SELECT CASE WHEN @Finish IS NULL THEN N'MISSING_OR_DEFINITION_NOT_VISIBLE'
 WHEN CHARINDEX(N'@LegacyReturn OUTPUT',@Finish)=0 THEN N'REVIEW_NO_REVIEWED_LOGOUT_OUTPUT_CALL_FOUND'
 ELSE N'REVIEW_OUTPUT_CALL_FOUND_NOT_A_COMPLETENESS_CHECK' END AS FinishReview,
 CASE WHEN @Finish IS NULL THEN NULL ELSE LEN(@Finish) END AS FinishDefinitionLength;
SELECT @Finish AS FinishProcedureText;

SELECT O.name AS ProcedureName,P.parameter_id,P.name AS ParameterName,
 TYPE_NAME(P.system_type_id) AS DataType,P.max_length,P.is_output
FROM sys.procedures AS O INNER JOIN sys.parameters AS P ON P.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo') AND O.name IN(N'user_logout',N'sp_FinishOfflineSession')
ORDER BY O.name,P.parameter_id;

SELECT O.name AS ObjectName,C.column_id,C.name AS ColumnName,
 TYPE_NAME(C.system_type_id) AS DataType,C.max_length,C.is_nullable
FROM sys.objects AS O INNER JOIN sys.columns AS C ON C.object_id=O.object_id
WHERE O.schema_id=SCHEMA_ID(N'dbo')
 AND O.name IN(N'OfflinePlayerSessions',N'BotAccountTime',N'OfflineBotDebitReceipt')
ORDER BY O.name,C.column_id;
