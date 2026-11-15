/* After the EXISTING /ranlife_create_auto 500 succeeds: stop all services.
   Restores ONLY the saved desired groups/maps in RanLifeAI. No player row writes.
   Preview first; set @Apply=1 only after PASS. Never remove the backup. */
USE [RanGame1];
SET NOCOUNT ON;
SET XACT_ABORT ON;
SET ANSI_NULLS ON;
SET ANSI_PADDING ON;
SET ANSI_WARNINGS ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET QUOTED_IDENTIFIER ON;
SET NUMERIC_ROUNDABORT OFF;
DECLARE @Apply bit; SET @Apply=0;
IF @@TRANCOUNT<>0 BEGIN RAISERROR('Run outside an existing transaction.',16,1); RETURN; END;
IF OBJECT_ID(N'dbo.RanLifeAI_ReuseCreator_Backup_20261023',N'U') IS NULL
BEGIN RAISERROR('Run preparation 01 first; its group/map backup is missing.',16,1); RETURN; END;
BEGIN TRY
 BEGIN TRANSACTION;
 DECLARE @Rows bigint;
 SELECT @Rows=COUNT_BIG(*) FROM dbo.RanLifeAI WITH(TABLOCKX,HOLDLOCK);
 IF @Rows<>500 OR (SELECT COUNT_BIG(*) FROM dbo.RanLifeAI_ReuseCreator_Backup_20261023 WITH(TABLOCKX,HOLDLOCK))<>500
  RAISERROR('Expected exactly 500 current/saved identities.',16,1);
 IF EXISTS(SELECT 1 FROM sys.triggers WHERE parent_id=OBJECT_ID(N'dbo.RanLifeAI') AND is_disabled=0)
  RAISERROR('An enabled registry trigger requires review.',16,1);
 SELECT @Rows=COUNT_BIG(*) FROM dbo.ChaInfo WITH(TABLOCKX,HOLDLOCK);
 SELECT @Rows=COUNT_BIG(*) FROM dbo.UserInven WITH(TABLOCKX,HOLDLOCK);
 IF EXISTS(SELECT 1 FROM dbo.RanLifeAI R
  FULL JOIN dbo.RanLifeAI_ReuseCreator_Backup_20261023 B ON B.UserNum=R.UserNum
  WHERE R.UserNum IS NULL OR B.UserNum IS NULL OR R.UserNum NOT BETWEEN 20000 AND 20499
   OR R.ChaNum IS NULL OR R.ChaNum<>R.UserNum OR R.Enabled<>B.Enabled
   OR R.TemplateChaNum<>0 OR R.LifecycleState<>1
   OR CONVERT(varbinary(66),R.AIName)<>CONVERT(varbinary(66),B.AIName)
   OR R.LeaseToken IS NOT NULL OR R.LeaseUntil IS NOT NULL OR R.LeaseFieldServerID IS NOT NULL
   OR R.DesiredMode<>0 OR R.DesiredActive<>0 OR R.DesiredFieldServerID<>0 OR R.DesiredChannel<>0
   OR R.DesiredMapMain<>0 OR R.DesiredMapSub<>0 OR R.DesiredRadius<>0
   OR R.DesiredRevision<>B.DesiredRevision+1)
  RAISERROR('Not all 500 are provisioned/idle, or desired settings changed. Do not overwrite or reset partial work.',16,1);
 IF EXISTS(SELECT 1 FROM dbo.RanLifeAI R WHERE
   (SELECT COUNT(*) FROM dbo.ChaInfo C WHERE C.ChaNum=R.UserNum AND C.UserNum=R.UserNum
     AND C.ChaDeleted=0 AND CONVERT(nvarchar(33),C.ChaName)=R.AIName
     AND C.ChaLevel=1
     AND ISNULL(DATALENGTH(C.ChaSkills),0)>0 AND ISNULL(DATALENGTH(C.ChaSkillSlot),0)>0
     AND ISNULL(DATALENGTH(C.ChaActionSlot),0)>0 AND ISNULL(DATALENGTH(C.ChaPutOnItems),0)>0
     AND ISNULL(DATALENGTH(C.ChaInven),0)>0 AND ISNULL(DATALENGTH(C.ChaQuest),0)>0
     AND ISNULL(DATALENGTH(C.ChaItemFood),0)>0 AND ISNULL(DATALENGTH(C.ChaActivity),0)>0
     AND ISNULL(DATALENGTH(C.ChaCodex),0)>0)<>1
   OR (SELECT COUNT(*) FROM dbo.UserInven U WHERE U.UserNum=R.UserNum AND U.SGNum=0)<>1)
  RAISERROR('A level-1 AI owner/name/native-data/storage check failed. Do not remove partial characters.',16,1);
 IF @Apply=0
 BEGIN SELECT N'PASS_PREVIEW_RESTORE_ORIGINAL_GROUPS_SET_APPLY_1' AS Result,500 AS VerifiedCharacters; ROLLBACK; RETURN; END;
 UPDATE R SET DesiredMode=B.DesiredMode,DesiredActive=B.DesiredActive,
  DesiredFieldServerID=B.DesiredFieldServerID,DesiredChannel=B.DesiredChannel,
  DesiredMapMain=B.DesiredMapMain,DesiredMapSub=B.DesiredMapSub,DesiredRadius=B.DesiredRadius,
  DesiredRevision=B.DesiredRevision+2,DesiredUpdatedAt=GETDATE(),UpdatedAt=GETDATE()
 FROM dbo.RanLifeAI R JOIN dbo.RanLifeAI_ReuseCreator_Backup_20261023 B ON B.UserNum=R.UserNum;
 IF @@ROWCOUNT<>500 RAISERROR('Expected exactly 500 restored desired settings.',16,1);
 COMMIT;
 SELECT N'PASS_ORIGINAL_GROUPS_AND_MAPS_RESTORED_500' AS Result;
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK;
 DECLARE @Error nvarchar(2048); SET @Error=ERROR_MESSAGE(); RAISERROR('%s',16,1,@Error);
END CATCH;

