/* Select RanGame1 in SSMS, then run this whole file once.
   Creates only the AI starter-kit journal and two procedures. No character,
   player, inventory, balance, desired assignment or lease rows are changed.
   Kit version 1 means one native box 7/3 (HP4/16, MP5/11, SP6/11; 12 hours).

   Claim: 1=new durable permission, 0=already completed, 2=pending; -1=denied.
   Finish: 1=completed/idempotent exact replay; -1=denied.
   Field must grant through native inventory, synchronously save the entire
   AI character successfully, then Finish with the same lease/intent revision.
   State1 survives every restart. NEVER delete/reset it to retry a free gift.
   A crash between Claim and Finish needs manual inventory/save review; this
   deliberately prefers a missed gift to a duplicated gift. No auto-regrant.
   Safe to rerun: existing version1 objects are checked and left unchanged. */
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF DB_NAME()<>N'RanGame1'
BEGIN RAISERROR('Select RanGame1. Nothing changed.',16,1); RETURN; END;
IF @@TRANCOUNT<>0
BEGIN RAISERROR('Use a connection without an open transaction. Nothing changed.',16,1); RETURN; END;
SET IMPLICIT_TRANSACTIONS OFF;
IF OBJECT_ID(N'dbo.RanLifeAI',N'U') IS NULL OR OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL
BEGIN RAISERROR('RanLifeAI/ChaInfo are required. Nothing changed.',16,1); RETURN; END;
IF COL_LENGTH(N'dbo.RanLifeAI',N'DesiredRevision') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'DesiredMode') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'DesiredActive') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'DesiredFieldServerID') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'DesiredChannel') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'LeaseFieldServerID') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'LeaseToken') IS NULL
 OR COL_LENGTH(N'dbo.RanLifeAI',N'LeaseUntil') IS NULL
BEGIN RAISERROR('RanLife desired-state/lease schema is missing. Nothing changed.',16,1); RETURN; END;

IF OBJECT_ID(N'dbo.RanLifeStarterPotionGrant') IS NOT NULL
 AND OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NULL
BEGIN RAISERROR('Starter potion journal name is already used by another object.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NOT NULL
BEGIN
 DECLARE @Expected TABLE(Name sysname,TypeID int,Bytes int,Nullable bit);
 INSERT INTO @Expected VALUES
 (N'UserNum',56,4,0),(N'ChaNum',56,4,0),(N'KitVersion',48,1,0),
 (N'State',48,1,0),(N'DesiredRevision',127,8,0),(N'LeaseToken',36,16,0),
 (N'FieldServerID',56,4,0),(N'Channel',56,4,0),
 (N'ClaimedAt',61,8,0),(N'CompletedAt',61,8,1);
 IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.RanLifeStarterPotionGrant'))<>10
  OR EXISTS(SELECT 1 FROM @Expected AS E LEFT JOIN sys.columns AS C
      ON C.object_id=OBJECT_ID(N'dbo.RanLifeStarterPotionGrant') AND C.name=E.Name
      WHERE C.column_id IS NULL OR C.system_type_id<>E.TypeID OR C.user_type_id<>E.TypeID
       OR C.max_length<>E.Bytes OR C.is_nullable<>E.Nullable)
  OR NOT EXISTS(SELECT 1 FROM sys.indexes AS I INNER JOIN sys.index_columns AS K
      ON K.object_id=I.object_id AND K.index_id=I.index_id
      INNER JOIN sys.columns AS C ON C.object_id=K.object_id AND C.column_id=K.column_id
      WHERE I.object_id=OBJECT_ID(N'dbo.RanLifeStarterPotionGrant') AND I.is_primary_key=1
       AND I.is_disabled=0 AND C.name=N'UserNum' AND K.key_ordinal=1
       AND (SELECT COUNT(*) FROM sys.index_columns AS X WHERE X.object_id=I.object_id
            AND X.index_id=I.index_id AND X.key_ordinal>0)=1)
  OR NOT EXISTS(SELECT 1 FROM sys.check_constraints
      WHERE parent_object_id=OBJECT_ID(N'dbo.RanLifeStarterPotionGrant')
       AND name=N'CK_RanLifeStarterPotionGrant_V1' AND is_disabled=0 AND is_not_trusted=0)
 BEGIN RAISERROR('Existing starter potion journal requires review. Nothing changed.',16,1); RETURN; END;
END;
IF (OBJECT_ID(N'dbo.sp_ClaimRanLifeStarterPotion') IS NOT NULL AND
     (OBJECT_ID(N'dbo.sp_ClaimRanLifeStarterPotion',N'P') IS NULL OR
      ISNULL(OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_ClaimRanLifeStarterPotion')),N'') NOT LIKE N'%RanLifeStarterPotionJournal_v1%'))
 OR (OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion') IS NOT NULL AND
     (OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion',N'P') IS NULL OR
      ISNULL(OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion')),N'') NOT LIKE N'%RanLifeStarterPotionJournal_v1%'))
BEGIN RAISERROR('Existing starter potion procedures require review. Nothing changed.',16,1); RETURN; END;

BEGIN TRY
 BEGIN TRANSACTION;
 IF OBJECT_ID(N'dbo.RanLifeStarterPotionGrant',N'U') IS NULL
 BEGIN
  CREATE TABLE dbo.RanLifeStarterPotionGrant
  (
   UserNum int NOT NULL,
   ChaNum int NOT NULL,
   KitVersion tinyint NOT NULL,
   State tinyint NOT NULL,
   DesiredRevision bigint NOT NULL,
   LeaseToken uniqueidentifier NOT NULL,
   FieldServerID int NOT NULL,
   Channel int NOT NULL,
   ClaimedAt datetime NOT NULL,
   CompletedAt datetime NULL,
   CONSTRAINT PK_RanLifeStarterPotionGrant PRIMARY KEY CLUSTERED(UserNum),
   CONSTRAINT CK_RanLifeStarterPotionGrant_V1 CHECK
    (UserNum BETWEEN 20050 AND 20499 AND ChaNum=UserNum AND KitVersion=1
     AND DesiredRevision>0 AND FieldServerID>=0 AND Channel>=0
     AND LeaseToken<>CONVERT(uniqueidentifier,'00000000-0000-0000-0000-000000000000')
     AND ((State=1 AND CompletedAt IS NULL) OR
          (State=2 AND CompletedAt IS NOT NULL AND CompletedAt>=ClaimedAt)))
  );
 END;
 IF OBJECT_ID(N'dbo.sp_ClaimRanLifeStarterPotion',N'P') IS NULL
 EXEC(N'CREATE PROCEDURE dbo.sp_ClaimRanLifeStarterPotion
  @UserNum int,@ChaNum int,@FieldServerID int,@Channel int,
  @LeaseToken uniqueidentifier,@Result int OUTPUT
 AS
 BEGIN
  /* RanLifeStarterPotionJournal_v1: durable at-most-once native kit 7/3. */
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0) NOT BETWEEN 20050 AND 20499
   OR ISNULL(@ChaNum,0)<>@UserNum OR ISNULL(@FieldServerID,-1)<0
   OR ISNULL(@Channel,-1)<0 OR @LeaseToken IS NULL
   OR @LeaseToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  SET IMPLICIT_TRANSACTIONS OFF;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Revision bigint,@State tinyint,@JournalCha int,@Kit tinyint;
   SELECT @Revision=R.DesiredRevision FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK,ROWLOCK)
    WHERE R.UserNum=@UserNum AND R.ChaNum=@ChaNum AND R.Enabled=1 AND R.LifecycleState=2
     AND R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0
     AND R.DesiredFieldServerID=@FieldServerID AND R.DesiredChannel=@Channel
     AND R.LeaseFieldServerID=@FieldServerID AND R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE()
     AND EXISTS(SELECT 1 FROM dbo.ChaInfo AS C
       WHERE C.ChaNum=@ChaNum AND C.UserNum=@UserNum AND C.ChaDeleted=0);
   IF @Revision IS NULL BEGIN ROLLBACK TRANSACTION; RETURN; END;
   SELECT @State=State,@JournalCha=ChaNum,@Kit=KitVersion
    FROM dbo.RanLifeStarterPotionGrant WITH(UPDLOCK,HOLDLOCK,ROWLOCK) WHERE UserNum=@UserNum;
   IF @State IS NOT NULL
   BEGIN
    IF @JournalCha<>@ChaNum OR @Kit<>1 OR @State NOT IN(1,2)
     BEGIN ROLLBACK TRANSACTION; RETURN; END;
    COMMIT TRANSACTION;
    SET @Result=CASE WHEN @State=2 THEN 0 ELSE 2 END;
    RETURN;
   END;
   INSERT INTO dbo.RanLifeStarterPotionGrant
    (UserNum,ChaNum,KitVersion,State,DesiredRevision,LeaseToken,FieldServerID,Channel,ClaimedAt,CompletedAt)
    VALUES(@UserNum,@ChaNum,1,1,@Revision,@LeaseToken,@FieldServerID,@Channel,GETDATE(),NULL);
   COMMIT TRANSACTION;
   SET @Result=1;
  END TRY
  BEGIN CATCH
   IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
   SET @Result=-1;
  END CATCH;
 END;');
 IF OBJECT_ID(N'dbo.sp_FinishRanLifeStarterPotion',N'P') IS NULL
 EXEC(N'CREATE PROCEDURE dbo.sp_FinishRanLifeStarterPotion
  @UserNum int,@ChaNum int,@FieldServerID int,@Channel int,
  @LeaseToken uniqueidentifier,@Result int OUTPUT
 AS
 BEGIN
  /* RanLifeStarterPotionJournal_v1: only after successful synchronous save. */
  SET NOCOUNT ON; SET XACT_ABORT ON; SET @Result=-1;
  IF @@TRANCOUNT<>0 OR ISNULL(@UserNum,0) NOT BETWEEN 20050 AND 20499
   OR ISNULL(@ChaNum,0)<>@UserNum OR ISNULL(@FieldServerID,-1)<0
   OR ISNULL(@Channel,-1)<0 OR @LeaseToken IS NULL
   OR @LeaseToken=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'') RETURN;
  SET IMPLICIT_TRANSACTIONS OFF;
  BEGIN TRY
   BEGIN TRANSACTION;
   DECLARE @Revision bigint,@State tinyint;
   SELECT @Revision=R.DesiredRevision FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK,ROWLOCK)
    WHERE R.UserNum=@UserNum AND R.ChaNum=@ChaNum AND R.Enabled=1 AND R.LifecycleState=2
     AND R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0
     AND R.DesiredFieldServerID=@FieldServerID AND R.DesiredChannel=@Channel
     AND R.LeaseFieldServerID=@FieldServerID AND R.LeaseToken=@LeaseToken AND R.LeaseUntil>=GETDATE()
     AND EXISTS(SELECT 1 FROM dbo.ChaInfo AS C
       WHERE C.ChaNum=@ChaNum AND C.UserNum=@UserNum AND C.ChaDeleted=0);
   IF @Revision IS NULL BEGIN ROLLBACK TRANSACTION; RETURN; END;
   SELECT @State=State FROM dbo.RanLifeStarterPotionGrant WITH(UPDLOCK,HOLDLOCK,ROWLOCK)
    WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND KitVersion=1
     AND DesiredRevision=@Revision AND LeaseToken=@LeaseToken
     AND FieldServerID=@FieldServerID AND Channel=@Channel;
   IF @State=2 BEGIN COMMIT TRANSACTION; SET @Result=1; RETURN; END;
   IF ISNULL(@State,0)<>1 BEGIN ROLLBACK TRANSACTION; RETURN; END;
   UPDATE dbo.RanLifeStarterPotionGrant SET State=2,CompletedAt=GETDATE()
    WHERE UserNum=@UserNum AND ChaNum=@ChaNum AND KitVersion=1 AND State=1
     AND DesiredRevision=@Revision AND LeaseToken=@LeaseToken
     AND FieldServerID=@FieldServerID AND Channel=@Channel;
   IF @@ROWCOUNT<>1 BEGIN ROLLBACK TRANSACTION; RETURN; END;
   COMMIT TRANSACTION;
   SET @Result=1;
  END TRY
  BEGIN CATCH
   IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
   SET @Result=-1;
  END CATCH;
 END;');
 COMMIT TRANSACTION;
 SELECT N'PASS_RANLIFE_STARTER_POTION_JOURNAL_V1' AS MigrationResult;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK TRANSACTION;
 DECLARE @Message nvarchar(2048);
 SET @Message=ERROR_MESSAGE();
 RAISERROR(@Message,16,1);
 RETURN;
END CATCH;

/* Read-only review. State1 is pending review, never permission to grant again.
   Tokens are deliberately omitted from operator output. */
SELECT UserNum,ChaNum,KitVersion,State,DesiredRevision,FieldServerID,Channel,
       ClaimedAt,CompletedAt,
       CASE WHEN State=1 THEN N'PENDING_REVIEW_NEVER_REGRANT' ELSE N'COMPLETE' END AS GrantStatus
FROM dbo.RanLifeStarterPotionGrant
ORDER BY UserNum;
