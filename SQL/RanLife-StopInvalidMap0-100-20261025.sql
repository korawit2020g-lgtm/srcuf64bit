/* Select RanGame1 in SSMS. Preview first with @Apply=0.
   Only the six exact AI identities 20050..20055, hunt map 0/100, Field0/channel0.
   No character/player edits, lease reset, deletion, schema or EXE changes.
   To apply the reviewed stop, change only @Apply to 1 and run again. */
SET NOCOUNT ON;
SET XACT_ABORT ON;
DECLARE @Apply bit;
SET @Apply=0;

IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1 before running this script.',16,1); RETURN; END;
IF @@TRANCOUNT<>0
BEGIN RAISERROR('Use a connection without an open transaction.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
BEGIN RAISERROR('Required game tables are missing. Nothing changed.',16,1); RETURN; END;

SELECT R.UserNum,R.ChaNum,R.AIName,R.Enabled,R.LifecycleState,
       R.DesiredMode,R.DesiredActive,R.DesiredMapMain,R.DesiredMapSub,
       R.DesiredFieldServerID,R.DesiredChannel,R.DesiredRevision,
       CASE WHEN C.ChaNum IS NOT NULL AND C.ChaDeleted=0
            THEN N'EXACT_AI_CHARACTER_LINK' ELSE N'STOP_REVIEW_CHARACTER_LINK' END AS LinkCheck
FROM dbo.RanLifeAI AS R
LEFT JOIN dbo.ChaInfo AS C ON C.ChaNum=R.ChaNum AND C.UserNum=R.UserNum
WHERE R.UserNum BETWEEN 20050 AND 20055
ORDER BY R.UserNum;

IF @Apply=0
BEGIN
    SELECT N'PREVIEW_ONLY_NO_CHANGES' AS AuditResult;
    RETURN;
END;

BEGIN TRY
    BEGIN TRANSACTION;
    DECLARE @LockedAI TABLE(UserNum int PRIMARY KEY);
    INSERT INTO @LockedAI(UserNum)
    SELECT UserNum FROM dbo.RanLifeAI WITH(UPDLOCK,HOLDLOCK)
    WHERE UserNum BETWEEN 20050 AND 20055;

    IF (SELECT COUNT(*) FROM @LockedAI)<>6
        RAISERROR('Expected exactly six AI rows 20050..20055. Nothing changed.',16,1);
    IF EXISTS(SELECT 1 FROM dbo.RanLifeAI AS R INNER JOIN @LockedAI AS T ON T.UserNum=R.UserNum
        WHERE R.ChaNum<>R.UserNum OR R.ChaNum IS NULL OR ISNULL(R.Enabled,0)<>1 OR ISNULL(R.LifecycleState,0) NOT IN(1,2)
           OR ISNULL(R.DesiredMode,0)<>1 OR R.DesiredActive IS NULL OR R.DesiredActive NOT IN(0,1)
           OR ISNULL(R.DesiredMapMain,-1)<>0 OR ISNULL(R.DesiredMapSub,-1)<>100
           OR ISNULL(R.DesiredFieldServerID,-1)<>0 OR ISNULL(R.DesiredChannel,-1)<>0
           OR R.DesiredRevision IS NULL OR R.DesiredRevision<0
           OR (R.DesiredActive=1 AND R.DesiredRevision=9223372036854775807))
        RAISERROR('AI intent differs from the reviewed map0/100 group. Nothing changed.',16,1);
    IF EXISTS(SELECT 1 FROM dbo.RanLifeAI AS R INNER JOIN @LockedAI AS T ON T.UserNum=R.UserNum
        WHERE NOT EXISTS(SELECT 1 FROM dbo.ChaInfo AS C WITH(UPDLOCK,HOLDLOCK)
            WHERE C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum AND C.ChaNum=R.UserNum AND C.ChaDeleted=0))
        RAISERROR('An exact owned AI character is missing. Nothing changed.',16,1);

    UPDATE R SET DesiredActive=0,DesiredRevision=DesiredRevision+1,DesiredUpdatedAt=GETDATE()
    FROM dbo.RanLifeAI AS R INNER JOIN @LockedAI AS T ON T.UserNum=R.UserNum
    WHERE R.DesiredActive=1;
    DECLARE @Stopped int;
    SET @Stopped=@@ROWCOUNT;
    COMMIT TRANSACTION;
    SELECT N'STOPPED_ONLY_REVIEWED_MAP0_100_AI' AS ApplyResult,@Stopped AS AffectedAI;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
    DECLARE @Message nvarchar(2048);
    SET @Message=ERROR_MESSAGE();
    RAISERROR(@Message,16,1);
END CATCH;
