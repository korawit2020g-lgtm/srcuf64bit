/* READ ONLY. Run in the Agent account database (the supplied database is RanUser).
   This never invokes authentication procedures or reads account/password rows.
   Matching parameter metadata alone does NOT establish the procedure body is safe. */
SET NOCOUNT ON;

SELECT DB_NAME() AS AccountDatabase,S.name AS SchemaName,P.name AS ProcedureName,
       P.modify_date AS LastModified,
       CASE WHEN M.definition IS NULL THEN N'BODY_UNAVAILABLE'
            ELSE N'BODY_REVIEW_REQUIRED' END AS DefinitionReview
FROM sys.procedures AS P
INNER JOIN sys.schemas AS S ON S.schema_id=P.schema_id
LEFT JOIN sys.sql_modules AS M ON M.object_id=P.object_id
WHERE S.name=N'dbo' AND P.name IN(N'user_verify',N'sp_OfflinePlayerReconnectAuth');

SELECT OBJECT_NAME(P.object_id) AS ProcedureName,P.parameter_id,P.name,
       TYPE_NAME(P.system_type_id) AS DataType,P.max_length,P.is_output
FROM sys.parameters AS P
WHERE P.object_id IN(OBJECT_ID(N'dbo.user_verify',N'P'),
                     OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth',N'P'))
ORDER BY ProcedureName,P.parameter_id;

DECLARE @Expected TABLE(ParameterID int,Name sysname,TypeID int,Length smallint,IsOutput bit);
INSERT @Expected VALUES(1,N'@userId',175,25,0);
INSERT @Expected VALUES(2,N'@userPass',175,25,0);
INSERT @Expected VALUES(3,N'@userIp',175,25,0);
INSERT @Expected VALUES(4,N'@SvrGrpNum',56,4,0);
INSERT @Expected VALUES(5,N'@SvrNum',56,4,0);
INSERT @Expected VALUES(6,N'@proPass',167,6,0);
INSERT @Expected VALUES(7,N'@proNum',167,2,0);
INSERT @Expected VALUES(8,N'@nReturn',56,4,1);

SELECT CASE
    WHEN OBJECT_ID(N'dbo.user_verify',N'P') IS NULL THEN N'FAIL_ORIGINAL_LOGIN_PROCEDURE_MISSING'
    WHEN OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth',N'P') IS NULL
        THEN N'NOT_INSTALLED_DO_NOT_ENABLE_OFFLINE_RECONNECT'
    WHEN (SELECT COUNT(*) FROM sys.parameters
          WHERE object_id=OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth'))<>8
      OR EXISTS(SELECT 1 FROM @Expected AS E
        LEFT JOIN sys.parameters AS P
          ON P.object_id=OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth')
         AND P.parameter_id=E.ParameterID
        WHERE P.name IS NULL OR P.name<>E.Name OR P.system_type_id<>E.TypeID
           OR P.max_length<>E.Length OR P.is_output<>E.IsOutput)
        THEN N'FAIL_RECONNECT_PROOF_SIGNATURE'
    WHEN OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_OfflinePlayerReconnectAuth')) IS NULL
        THEN N'FAIL_RECONNECT_PROOF_BODY_UNAVAILABLE'
    ELSE N'SIGNATURE_OK_BODY_AND_SERVER_INTEGRATION_STILL_REQUIRE_REVIEW'
END AS AuditResult;
