/* =========================================================
   RESET RAN SERVER DATA
   - RanGame1 : DELETE ALL user tables and reset identities
   - RanLog   : DELETE ALL user tables and reset identities
   - RanUser  : PRESERVED (not used by this script)
   - RanShop  : PRESERVED (not used by this script)

   WARNING: This deletes every row from every non-system table in
   RanGame1 and RanLog. Back up both databases before running.
   This file has been edited only; it has NOT been executed.
   ========================================================= */

SET NOCOUNT ON;
SET XACT_ABORT ON;
GO

/* =========================================================
   1. RanGame1
   ========================================================= */
USE [RanGame1];
GO

DECLARE @SchemaName sysname;
DECLARE @TableName  sysname;
DECLARE @FullName   nvarchar(517);
DECLARE @SQL        nvarchar(max);

PRINT N'===== RESET RanGame1 =====';

-- ปิด Constraint และ Trigger ทุกตารางใน RanGame1
DECLARE curDisable CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curDisable;
FETCH NEXT FROM curDisable INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);

    SET @SQL = N'ALTER TABLE ' + @FullName + N' NOCHECK CONSTRAINT ALL;';
    EXEC sys.sp_executesql @SQL;

    SET @SQL = N'DISABLE TRIGGER ALL ON ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    FETCH NEXT FROM curDisable INTO @SchemaName, @TableName;
END

CLOSE curDisable;
DEALLOCATE curDisable;

-- ลบข้อมูลทุกตารางและ reset identity
DECLARE curDelete CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curDelete;
FETCH NEXT FROM curDelete INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);
    PRINT N'DELETE ' + @FullName;

    SET @SQL = N'DELETE FROM ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    IF EXISTS
    (
        SELECT 1
        FROM sys.identity_columns
        WHERE object_id = OBJECT_ID(@FullName)
    )
    BEGIN
        SET @SQL = N'DBCC CHECKIDENT (''' + REPLACE(@FullName, N'''', N'''''') + N''', RESEED, 0) WITH NO_INFOMSGS;';
        EXEC sys.sp_executesql @SQL;
    END

    FETCH NEXT FROM curDelete INTO @SchemaName, @TableName;
END

CLOSE curDelete;
DEALLOCATE curDelete;

-- เปิด Trigger และตรวจ/เปิด Constraint กลับ
DECLARE curEnable CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curEnable;
FETCH NEXT FROM curEnable INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);

    SET @SQL = N'ENABLE TRIGGER ALL ON ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    SET @SQL = N'ALTER TABLE ' + @FullName + N' WITH CHECK CHECK CONSTRAINT ALL;';
    EXEC sys.sp_executesql @SQL;

    FETCH NEXT FROM curEnable INTO @SchemaName, @TableName;
END

CLOSE curEnable;
DEALLOCATE curEnable;

PRINT N'RanGame1 COMPLETE';
GO

/* =========================================================
   2. RanLog
   ========================================================= */
USE [RanLog];
GO

DECLARE @SchemaName sysname;
DECLARE @TableName  sysname;
DECLARE @FullName   nvarchar(517);
DECLARE @SQL        nvarchar(max);

PRINT N'===== RESET RanLog =====';

-- ปิด Constraint และ Trigger ทุกตารางใน RanLog
DECLARE curDisable CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curDisable;
FETCH NEXT FROM curDisable INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);

    SET @SQL = N'ALTER TABLE ' + @FullName + N' NOCHECK CONSTRAINT ALL;';
    EXEC sys.sp_executesql @SQL;

    SET @SQL = N'DISABLE TRIGGER ALL ON ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    FETCH NEXT FROM curDisable INTO @SchemaName, @TableName;
END

CLOSE curDisable;
DEALLOCATE curDisable;

-- ลบข้อมูลทุกตารางและ reset identity
DECLARE curDelete CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curDelete;
FETCH NEXT FROM curDelete INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);
    PRINT N'DELETE ' + @FullName;

    SET @SQL = N'DELETE FROM ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    IF EXISTS
    (
        SELECT 1
        FROM sys.identity_columns
        WHERE object_id = OBJECT_ID(@FullName)
    )
    BEGIN
        SET @SQL = N'DBCC CHECKIDENT (''' + REPLACE(@FullName, N'''', N'''''') + N''', RESEED, 0) WITH NO_INFOMSGS;';
        EXEC sys.sp_executesql @SQL;
    END

    FETCH NEXT FROM curDelete INTO @SchemaName, @TableName;
END

CLOSE curDelete;
DEALLOCATE curDelete;

-- เปิด Trigger และตรวจ/เปิด Constraint กลับ
DECLARE curEnable CURSOR LOCAL FAST_FORWARD FOR
SELECT SCHEMA_NAME(schema_id), name
FROM sys.tables
WHERE is_ms_shipped = 0;

OPEN curEnable;
FETCH NEXT FROM curEnable INTO @SchemaName, @TableName;

WHILE @@FETCH_STATUS = 0
BEGIN
    SET @FullName = QUOTENAME(@SchemaName) + N'.' + QUOTENAME(@TableName);

    SET @SQL = N'ENABLE TRIGGER ALL ON ' + @FullName + N';';
    EXEC sys.sp_executesql @SQL;

    SET @SQL = N'ALTER TABLE ' + @FullName + N' WITH CHECK CHECK CONSTRAINT ALL;';
    EXEC sys.sp_executesql @SQL;

    FETCH NEXT FROM curEnable INTO @SchemaName, @TableName;
END

CLOSE curEnable;
DEALLOCATE curEnable;

PRINT N'RanLog COMPLETE';
GO

/* =========================================================
   3. Reset character summary fields in RanUser
   Preserve account rows and all other RanUser data.
   ========================================================= */
IF DB_ID(N'RanUser') IS NULL
    THROW 50003, 'Required database RanUser does not exist.', 1;
GO

UPDATE [RanUser].[dbo].[UserInfo]
SET [ChaRemain] = 2,
    [ChaName] = N'',
    [PlayTime] = 0;
GO

PRINT N'Finished. RanUser account rows were preserved; only ChaRemain, ChaName, and PlayTime were reset. RanShop was not modified.';
GO
