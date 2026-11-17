/* READ ONLY. Run the whole file in normal SSMS. */
USE [RanGame1];
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1' BEGIN RAISERROR('Select RanGame1.',16,1);RETURN;END;
SELECT DB_NAME() AS GameDatabase,CONVERT(sysname,SERVERPROPERTY('ServerName')) AS SQLServer,N'RanUser' AS ExpectedUserDatabase,20 AS DesiredRoundLimit,260 AS RequiredLevel,200 AS ResetLevel,50 AS Cost;
SELECT name,type_desc FROM sys.objects WHERE name IN(N'ChaInfo',N'UFPaidRebirthConfig',N'UFPaidRebirthState',N'UFPaidRebirthLog',N'sp_UFPaidRebirth');
IF OBJECT_ID(N'dbo.UFPaidRebirthConfig',N'U') IS NULL OR OBJECT_ID(N'dbo.UFPaidRebirthState',N'U') IS NULL OR OBJECT_ID(N'dbo.UFPaidRebirthLog',N'U') IS NULL OR OBJECT_ID(N'dbo.sp_UFPaidRebirth',N'P') IS NULL
BEGIN RAISERROR('Existing paid-rebirth installation is incomplete; do not run cap upgrade.',16,1);RETURN;END;
EXEC(N'SELECT ConfigKey,ContractVersion,UserDatabase AS PreservedBinding FROM dbo.UFPaidRebirthConfig;
SELECT COUNT_BIG(*) AS StateRows,MIN(RoundNum) AS MinRound,MAX(RoundNum) AS MaxRound FROM dbo.UFPaidRebirthState;
SELECT COUNT_BIG(*) AS ReceiptRows,MIN(RoundNum) AS MinReceiptRound,MAX(RoundNum) AS MaxReceiptRound FROM dbo.UFPaidRebirthLog;');
SELECT OBJECT_NAME(parent_object_id) AS TableName,name,definition,is_disabled,is_not_trusted FROM sys.check_constraints
 WHERE parent_object_id IN(OBJECT_ID(N'dbo.UFPaidRebirthState'),OBJECT_ID(N'dbo.UFPaidRebirthLog')) AND definition LIKE N'%RoundNum%';
SELECT OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_UFPaidRebirth')) AS ExistingProcedureForBackup;
PRINT 'READ ONLY. Back up RanGame1 and deploy matching cap20 EXEs on every channel before enabling players.';
