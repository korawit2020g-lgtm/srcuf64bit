/* READ ONLY. Run after /ranlife_create_auto 500 finishes. */
SET NOCOUNT ON;
DECLARE @First int = 20000, @Last int = 20499;

USE [RanGame1];

SELECT COUNT(*) AS RegistryRows,
       MIN(UserNum) AS MinUserNum,
       MAX(UserNum) AS MaxUserNum,
       MIN(ChaNum) AS MinChaNum,
       MAX(ChaNum) AS MaxChaNum,
       SUM(CASE WHEN UserNum = ChaNum THEN 0 ELSE 1 END) AS IdentityMismatchRows,
       SUM(CASE WHEN LifecycleState IN (1,2) AND Enabled = 1 THEN 0 ELSE 1 END) AS NotReadyRows
FROM dbo.RanLifeAI WITH (NOLOCK);

SELECT COUNT(*) AS ActiveReservedCharacters,
       COUNT(DISTINCT UserNum) AS DistinctReservedUsers,
       MIN(ChaNum) AS MinChaNum,
       MAX(ChaNum) AS MaxChaNum
FROM dbo.ChaInfo WITH (NOLOCK)
WHERE ChaDeleted = 0 AND ChaNum BETWEEN @First AND @Last;

SELECT COUNT(*) AS ReservedUserInventories
FROM dbo.UserInven WITH (NOLOCK)
WHERE UserNum BETWEEN @First AND @Last;

SELECT CONVERT(bigint, IDENT_SEED(N'dbo.RanLifeAI')) AS RegistryIdentitySeed,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.RanLifeAI')) AS RegistryIdentityCurrent,
       CONVERT(bigint, IDENT_CURRENT(N'dbo.ChaInfo')) AS ChaInfoIdentityCurrent;

SELECT CASE
    WHEN (SELECT COUNT(*) FROM dbo.RanLifeAI) <> 500 THEN 'FAIL_REGISTRY_COUNT'
    WHEN EXISTS (SELECT 1 FROM dbo.RanLifeAI
                 WHERE UserNum NOT BETWEEN @First AND @Last OR
                       ChaNum NOT BETWEEN @First AND @Last OR
                       UserNum <> ChaNum OR Enabled <> 1 OR LifecycleState NOT IN (1,2))
        THEN 'FAIL_REGISTRY_IDENTITY'
    WHEN (SELECT COUNT(*) FROM dbo.ChaInfo
          WHERE ChaDeleted = 0 AND ChaNum BETWEEN @First AND @Last AND UserNum = ChaNum) <> 500
        THEN 'FAIL_CHARACTER_ROWS'
    WHEN (SELECT COUNT(*) FROM dbo.UserInven WHERE UserNum BETWEEN @First AND @Last) <> 500
        THEN 'FAIL_USER_INVENTORY_ROWS'
    WHEN EXISTS (SELECT 1 FROM RanUser.dbo.UserInfo WHERE UserNum BETWEEN @First AND @Last) OR
         EXISTS (SELECT 1 FROM RanUser.dbo.FullUserInfo WHERE UserNum BETWEEN @First AND @Last)
        THEN 'FAIL_REAL_ACCOUNT_COLLISION'
    WHEN CONVERT(bigint, IDENT_CURRENT(N'dbo.ChaInfo')) <> @Last
        THEN 'FAIL_CHARACTER_IDENTITY_NOT_COMPLETE'
    ELSE 'PASS_IDENTITY_20000_TO_20499'
END AS VerificationResult;
