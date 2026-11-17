-- Disables new grants; previously committed receipts remain queryable and replayable.
:ON ERROR EXIT
USE [RanGame1];
GO
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1' OR OBJECT_ID(N'dbo.UFAccountRewardSettings',N'U') IS NULL
BEGIN
    RAISERROR('AccountRewards33: installation missing or wrong database.',16,1);
    RETURN;
END;
UPDATE dbo.UFAccountRewardSettings SET Enabled=0 WHERE ID=1 AND SchemaVersion=1;
IF @@ROWCOUNT<>1 RAISERROR('AccountRewards33: settings schema/version mismatch.',16,1);
GO
