/* Ran Life M2 - read-only verification after an authorized migration. */
SET NOCOUNT ON;
SET TRANSACTION ISOLATION LEVEL READ UNCOMMITTED;
USE [RanGame1];

SELECT OBJECT_ID(N'dbo.RanLifeAI', N'U') AS RegistryObjectID;

SELECT OBJECT_SCHEMA_NAME(object_id) AS SchemaName, name AS ObjectName, type_desc
FROM sys.objects
WHERE object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U');

IF OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NOT NULL
BEGIN
    SELECT CASE WHEN
        COL_LENGTH(N'dbo.RanLifeAI', N'UserNum') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'ChaNum') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'TemplateChaNum') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'AIName') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LifecycleState') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'Enabled') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LeaseFieldServerID') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LeaseToken') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LeaseUntil') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LastSavedAt') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'LastError') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'CreatedAt') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'UpdatedAt') IS NOT NULL AND
        COL_LENGTH(N'dbo.RanLifeAI', N'RowVersion') IS NOT NULL
        THEN 1 ELSE 0 END AS RequiredSchemaShapeOK;

    SELECT c.column_id AS ColumnOrder,
           c.name AS ColumnName,
           TYPE_NAME(c.user_type_id) AS DataType,
           c.max_length AS MaxLengthBytes,
           c.is_nullable AS IsNullable,
           c.is_identity AS IsIdentity
    FROM sys.columns AS c
    WHERE c.object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U')
    ORDER BY c.column_id;

    SELECT CONVERT(bigint, seed_value) AS IdentitySeed,
           CONVERT(bigint, increment_value) AS IdentityIncrement,
           CONVERT(bigint, last_value) AS IdentityLastValue
    FROM sys.identity_columns
    WHERE object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U')
      AND name = N'UserNum';

    SELECT i.name AS IndexName,
           i.is_unique AS IsUnique,
           i.has_filter AS HasFilter,
           i.filter_definition AS FilterDefinition
    FROM sys.indexes AS i
    WHERE i.object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U')
      AND i.name IS NOT NULL
    ORDER BY i.index_id;

    SELECT cc.name AS ConstraintName,
           cc.definition AS ConstraintDefinition
    FROM sys.check_constraints AS cc
    WHERE cc.parent_object_id = OBJECT_ID(N'dbo.RanLifeAI', N'U')
    ORDER BY cc.name;

    SELECT COUNT(*) AS RegistryRows,
           COALESCE(SUM(CASE WHEN ChaNum IS NULL THEN 1 ELSE 0 END), 0) AS ProvisioningRows,
           COALESCE(SUM(CASE WHEN ChaNum IS NOT NULL THEN 1 ELSE 0 END), 0) AS BoundRows,
           COALESCE(SUM(CASE WHEN LeaseUntil >= GETDATE() THEN 1 ELSE 0 END), 0) AS LiveLeases
    FROM dbo.RanLifeAI WITH (NOLOCK);
END;

SELECT (SELECT COUNT(*) FROM dbo.ChaInfo WITH (NOLOCK)
        WHERE UserNum BETWEEN 1500000000 AND 1999999999) AS ReservedChaInfoRows,
       (SELECT COUNT(*) FROM dbo.UserInven WITH (NOLOCK)
        WHERE UserNum BETWEEN 1500000000 AND 1999999999) AS ReservedUserInvenRows;
