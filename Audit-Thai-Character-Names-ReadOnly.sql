/* READ ONLY. No character names, rows, collation or schema are changed.
   Run against the same RanGame1 instance used by the game server.
   Do not send account passwords or connection strings. */
USE [RanGame1];
SET NOCOUNT ON;

SELECT @@SERVERNAME AS SqlServer,
       DB_NAME() AS SelectedDatabase,
       CONVERT(nvarchar(128), DATABASEPROPERTYEX(DB_NAME(), 'Collation')) AS DatabaseCollation;

SELECT OBJECT_NAME(C.object_id) AS TableName, C.name AS ColumnName,
       T.name AS DataType, C.max_length AS MaxBytes, C.collation_name AS ColumnCollation,
       COLLATIONPROPERTY(C.collation_name, 'CodePage') AS ColumnCodePage
FROM sys.columns AS C
INNER JOIN sys.types AS T ON C.user_type_id = T.user_type_id
WHERE (C.object_id = OBJECT_ID(N'dbo.ChaInfo', N'U') AND C.name = N'ChaName')
   OR (C.object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U') AND C.name = N'AIName');

/* Names from outside the reserved AI identity range. */
SELECT TOP (20) C.ChaNum, C.UserNum,
       CONVERT(nvarchar(100), C.ChaName) AS StoredCharacterName,
       CONVERT(varchar(202), CONVERT(varbinary(100), C.ChaName), 1) AS StoredNameHex,
       CASE WHEN CHARINDEX(N'?', CONVERT(nvarchar(100), C.ChaName)) > 0
            THEN 'HAS_LITERAL_QUESTION_MARK_REVIEW'
            ELSE 'NO_LITERAL_QUESTION_MARK' END AS NameObservation
FROM dbo.ChaInfo AS C
WHERE C.UserNum NOT BETWEEN 20000 AND 20499
ORDER BY CASE WHEN CHARINDEX(N'?', CONVERT(nvarchar(100), C.ChaName)) > 0
              THEN 0 ELSE 1 END, C.ChaNum;

/* The AI link sample is optional and never adopts/changes any character. */
IF OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NOT NULL
BEGIN
    SELECT TOP (20) R.UserNum, R.ChaNum,
           CONVERT(nvarchar(100), R.AIName) AS StoredAIName,
           CONVERT(nvarchar(100), C.ChaName) AS StoredCharacterName,
           CONVERT(varchar(202), CONVERT(varbinary(100), C.ChaName), 1) AS StoredCharacterHex
    FROM dbo.RanLifeAI AS R
    LEFT JOIN dbo.ChaInfo AS C ON C.UserNum = R.UserNum AND C.ChaNum = R.ChaNum
    WHERE R.UserNum BETWEEN 20000 AND 20499
    ORDER BY R.UserNum;
END;

SELECT 'END_READ_ONLY_NAME_AUDIT_NOT_A_RUNTIME_PASS' AS AuditResult;
