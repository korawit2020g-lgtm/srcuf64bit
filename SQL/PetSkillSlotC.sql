-- Run manually in the GAME database after a backup, with game servers stopped.
-- Additive only: existing B unlocks, learned skills and item types are unchanged.
-- Deploy matching client + Agent/Field binaries together; pet packet sizes changed.
IF OBJECT_ID('dbo.PetInfo','U') IS NULL OR OBJECT_ID('dbo.PetInven','U') IS NULL
BEGIN
 RAISERROR('PetInfo/PetInven missing: select the GAME database.',16,1);
 SET NOEXEC ON; -- Prevent later GO batches from creating procedures in a wrong DB.
END;
GO
-- Do not add columns to PetInfo: legacy sp_InsertPet may use implicit INSERTs.
-- The key follows the pet across trades/rebirth, just like its existing B flag.
IF OBJECT_ID('dbo.PetSkillSlotC','U') IS NULL
 CREATE TABLE dbo.PetSkillSlotC (
  PetNum int NOT NULL PRIMARY KEY,
  Enabled bit NOT NULL DEFAULT(1)
 );
GO
IF OBJECT_ID('dbo.sp_UpdatePetTripleSkill','P') IS NULL
 EXEC('CREATE PROCEDURE dbo.sp_UpdatePetTripleSkill AS RETURN');
GO
ALTER PROCEDURE dbo.sp_UpdatePetTripleSkill
 @ChaNum int, @PetNum int, @Enabled bit, @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @ChaNum<=0 OR @PetNum<=0 OR @Enabled<>1 RETURN;
 BEGIN TRAN;
 IF NOT EXISTS (SELECT 1 FROM dbo.PetInfo WITH(UPDLOCK,HOLDLOCK)
  WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetDualSkill=1)
 BEGIN ROLLBACK; RETURN; END;
 IF EXISTS (SELECT 1 FROM dbo.PetSkillSlotC WITH(UPDLOCK,HOLDLOCK) WHERE PetNum=@PetNum)
  UPDATE dbo.PetSkillSlotC SET Enabled=1 WHERE PetNum=@PetNum;
 ELSE
  INSERT dbo.PetSkillSlotC(PetNum,Enabled) VALUES(@PetNum,1);
 SET @Result=0;
 COMMIT;
END;
GO
IF OBJECT_ID('dbo.sp_UpdatePetSkillC','P') IS NULL
 EXEC('CREATE PROCEDURE dbo.sp_UpdatePetSkillC AS RETURN');
GO
ALTER PROCEDURE dbo.sp_UpdatePetSkillC
 @ChaNum int, @PetNum int, @MID int, @SID int, @Active bit, @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @ChaNum<=0 OR @PetNum<=0 RETURN;
 BEGIN TRAN;
 IF NOT EXISTS (SELECT 1 FROM dbo.PetInfo WITH(UPDLOCK,HOLDLOCK)
  WHERE PetNum=@PetNum AND PetChaNum=@ChaNum
   AND PetDualSkill=1)
 BEGIN ROLLBACK; RETURN; END;
 IF NOT EXISTS (SELECT 1 FROM dbo.PetSkillSlotC WITH(UPDLOCK,HOLDLOCK)
  WHERE PetNum=@PetNum AND Enabled=1)
 BEGIN ROLLBACK; RETURN; END;
 IF NOT EXISTS (SELECT 1 FROM dbo.PetInven WITH(UPDLOCK,HOLDLOCK)
  WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetInvenType=3
   AND PetInvenMID=@MID AND PetInvenSID=@SID)
 BEGIN ROLLBACK; RETURN; END;
 IF @Active=1
 BEGIN
  -- Do not steal a skill assigned to A or B.
  IF EXISTS (SELECT 1 FROM dbo.PetInven
   WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetInvenType=3
    AND PetInvenMID=@MID AND PetInvenSID=@SID AND PetInvenAvailable IN(1,2))
  BEGIN ROLLBACK; RETURN; END;
  UPDATE dbo.PetInven SET PetInvenAvailable=0
   WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetInvenType=3
    AND PetInvenAvailable=3;
  UPDATE dbo.PetInven SET PetInvenAvailable=3
   WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetInvenType=3
    AND PetInvenMID=@MID AND PetInvenSID=@SID;
 END
 ELSE
  UPDATE dbo.PetInven SET PetInvenAvailable=0
   WHERE PetNum=@PetNum AND PetChaNum=@ChaNum AND PetInvenType=3
    AND PetInvenMID=@MID AND PetInvenSID=@SID AND PetInvenAvailable=3;
 SET @Result=0;
 COMMIT;
END;
GO
SET NOEXEC OFF;
GO
