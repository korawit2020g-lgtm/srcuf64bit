-- Read-only diagnostics. Run in the GAME database configured for ServerField.
-- NULL object IDs indicate a missing object, wrong database, or unavailable metadata.
SELECT DB_NAME() AS CurrentDatabase,
 OBJECT_ID('dbo.BotAccountTime','U') AS NormalTimeTable,
 OBJECT_ID('dbo.sp_BotAccountTime','P') AS NormalTimeProcedure,
 OBJECT_ID('dbo.BotPremiumTime','U') AS PremiumTimeTable,
 OBJECT_ID('dbo.sp_BotPremiumTime','P') AS PremiumTimeProcedure;
