/*
  READ ONLY.  Run in SSMS before the M5.2 maintenance migration.
  The intended RanLife block is 20000..20499 for both UserNum and ChaNum.
*/
SET NOCOUNT ON;

DECLARE @First int = 20000, @Last int = 20499;

USE [RanGame1];

SELECT DB_NAME() AS DatabaseName,
       ISNULL(MAX(ChaNum), 0) AS MaxChaNum,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.ChaInfo')) AS ChaInfoIdentityCurrent,
       CONVERT(bigint, IDENT_INCR(N'dbo.ChaInfo')) AS ChaInfoIdentityIncrement
FROM dbo.ChaInfo WITH (NOLOCK);

SELECT
    SUM(CASE WHEN ChaNum BETWEEN @First AND @Last THEN 1 ELSE 0 END) AS ReservedChaNumRows,
    SUM(CASE WHEN UserNum BETWEEN @First AND @Last THEN 1 ELSE 0 END) AS ReservedUserNumCharacterRows,
    SUM(CASE WHEN ChaNum BETWEEN @First AND @Last AND ChaDeleted = 0 THEN 1 ELSE 0 END) AS ReservedActiveCharacters
FROM dbo.ChaInfo WITH (NOLOCK);

SELECT COUNT(*) AS ReservedUserInvenRows
FROM dbo.UserInven WITH (NOLOCK)
WHERE UserNum BETWEEN @First AND @Last;

SELECT OBJECT_ID(N'dbo.RanLifeAI', N'U') AS RegistryObjectID,
       CASE WHEN OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NULL THEN NULL
            ELSE CONVERT(bigint, IDENT_CURRENT(N'dbo.RanLifeAI')) END AS RegistryIdentityCurrent;

IF OBJECT_ID(N'dbo.RanLifeAI', N'U') IS NOT NULL
BEGIN
    SELECT COUNT(*) AS RegistryRows,
           SUM(CASE WHEN LeaseToken IS NOT NULL OR LeaseFieldServerID IS NOT NULL OR
                         LeaseUntil IS NOT NULL OR LifecycleState = 2 THEN 1 ELSE 0 END) AS LiveOrLeasedRows,
           MIN(UserNum) AS MinRegistryUserNum,
           MAX(UserNum) AS MaxRegistryUserNum
    FROM dbo.RanLifeAI WITH (NOLOCK);
END;

USE [RanUser];

SELECT DB_NAME() AS DatabaseName,
       (SELECT ISNULL(MAX(UserNum), 0) FROM dbo.UserInfo WITH (NOLOCK)) AS MaxUserInfoUserNum,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.UserInfo')) AS UserInfoIdentityCurrent,
       (SELECT COUNT(*) FROM dbo.UserInfo WITH (NOLOCK)
        WHERE UserNum BETWEEN @First AND @Last) AS ReservedUserInfoRows,
       (SELECT COUNT(*) FROM dbo.FullUserInfo WITH (NOLOCK)
        WHERE UserNum BETWEEN @First AND @Last) AS ReservedFullUserInfoRows;

SELECT CASE
    WHEN EXISTS (SELECT 1 FROM RanGame1.dbo.ChaInfo WITH (NOLOCK)
                 WHERE ChaNum BETWEEN @First AND @Last OR UserNum BETWEEN @First AND @Last)
      OR EXISTS (SELECT 1 FROM RanGame1.dbo.UserInven WITH (NOLOCK)
                 WHERE UserNum BETWEEN @First AND @Last)
      OR EXISTS (SELECT 1 FROM dbo.UserInfo WITH (NOLOCK)
                 WHERE UserNum BETWEEN @First AND @Last)
      OR EXISTS (SELECT 1 FROM dbo.FullUserInfo WITH (NOLOCK)
                 WHERE UserNum BETWEEN @First AND @Last)
    THEN 'BLOCKED_RESERVED_RANGE_OCCUPIED'
    ELSE 'READY_RESERVED_RANGE_EMPTY'
END AS PreflightResult;
