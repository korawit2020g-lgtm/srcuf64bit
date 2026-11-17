/* READ ONLY. After the cap20 upgrade; normal SSMS. */
USE [RanGame1];
SET NOCOUNT ON;
IF DB_NAME()<>N'RanGame1' OR OBJECT_ID(N'dbo.UFPaidRebirthConfig',N'U') IS NULL OR OBJECT_ID(N'dbo.UFPaidRebirthState',N'U') IS NULL OR OBJECT_ID(N'dbo.UFPaidRebirthLog',N'U') IS NULL OR OBJECT_ID(N'dbo.sp_UFPaidRebirth',N'P') IS NULL
BEGIN RAISERROR('Rebirth20 verify: select the upgraded RanGame1.',16,1);RETURN;END;
DECLARE @Expected20 nvarchar(max);SET @Expected20=N'ALTER PROCEDURE dbo.sp_UFPaidRebirth
 @UserNum int,@ChaNum int,@Operation varchar(36),@Mode int,@Round int,
 @Dex int,@Intel int,@Strong int,@Power int,@Spirit int,@Strength int,
 @StatsRemain int,@SkillPoint bigint,@StatsPerLevel int,@SkillsPerLevel int,
 @UserDatabase sysname,@UserServer sysname
AS
BEGIN
 -- UF_PAID_REBIRTH_V1
 -- UF_PAID_REBIRTH_CAP20_V1
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Result int,@CurrentRound int,@ExtraStats int,@ExtraSkills bigint,
  @Points bigint,@Online bigint,@Level int,@Replay int,@Lock int,@Locked bit,
  @SQL nvarchar(max),@Wallet nvarchar(776),@Guid uniqueidentifier,@Snapshot bit,
  @Owner int,@Resource nvarchar(128),@Changed int;
 SELECT @Result=0,@CurrentRound=0,@ExtraStats=0,@ExtraSkills=0,@Points=0,@Online=0,
  @Level=0,@Replay=0,@Locked=0,@Snapshot=0;
 SET @Resource=N''UFRebirth.Character.''+CONVERT(nvarchar(20),@ChaNum);
 BEGIN TRY
  IF @UserNum<=0 OR @ChaNum<=0 OR @Mode NOT IN(0,1,2) OR @Round<0 OR @Round>=20
   OR @StatsPerLevel NOT BETWEEN 0 AND 65535 OR @SkillsPerLevel NOT BETWEEN 0 AND 65535
   OR @Dex NOT BETWEEN 0 AND 65535 OR @Intel NOT BETWEEN 0 AND 65535
   OR @Strong NOT BETWEEN 0 AND 65535 OR @Power NOT BETWEEN 0 AND 65535
   OR @Spirit NOT BETWEEN 0 AND 65535 OR @Strength NOT BETWEEN 0 AND 65535
   OR @StatsRemain NOT BETWEEN 0 AND 65535 OR @SkillPoint NOT BETWEEN 0 AND 4294967295
   OR @UserNum IS NULL OR @ChaNum IS NULL OR @Mode IS NULL OR @Round IS NULL
   OR @StatsPerLevel IS NULL OR @SkillsPerLevel IS NULL OR @Operation IS NULL
   OR @UserDatabase IS NULL OR @UserServer IS NULL
   OR @@TRANCOUNT<>0 RAISERROR(''Invalid rebirth request.'',16,1);
  SET @Guid=CONVERT(uniqueidentifier,@Operation);
  IF @Guid=CONVERT(uniqueidentifier,''00000000-0000-0000-0000-000000000000'')
   RAISERROR(''Invalid operation.'',16,1);
  IF @UserServer<>CONVERT(sysname,SERVERPROPERTY(''ServerName'')) OR
   NOT EXISTS(SELECT 1 FROM dbo.UFPaidRebirthConfig WHERE ConfigKey=1 AND ContractVersion=1 AND UserDatabase=@UserDatabase)
   RAISERROR(''The native USER wallet binding differs.'',16,1);
  SET @Wallet=QUOTENAME(@UserDatabase)+N''.dbo.UserInfo'';
  EXEC @Lock=sys.sp_getapplock @Resource=@Resource,@LockMode=''Exclusive'',@LockOwner=''Session'',@LockTimeout=5000;
  IF @Lock<0 RAISERROR(''Character is busy.'',16,1);
  SET @Locked=1;
  BEGIN TRAN;
  SELECT @Owner=UserNum,@Level=ChaLevel,@Snapshot=CASE WHEN ChaDex=@Dex AND ChaIntel=@Intel
   AND ChaStrong=@Strong AND ChaPower=@Power AND ChaSpirit=@Spirit AND ChaStrength=@Strength
   AND ChaStRemain=@StatsRemain AND CONVERT(bigint,ChaSkillPoint)=@SkillPoint THEN 1 ELSE 0 END
   FROM dbo.ChaInfo WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ChaNum AND ChaDeleted=0;
  IF @Owner IS NULL OR @Owner<>@UserNum RAISERROR(''Character ownership differs.'',16,1);
  SELECT @CurrentRound=RoundNum,@ExtraStats=ExtraStats,@ExtraSkills=ExtraSkills
   FROM dbo.UFPaidRebirthState WITH(UPDLOCK,HOLDLOCK) WHERE ChaNum=@ChaNum AND UserNum=@UserNum;
  IF EXISTS(SELECT 1 FROM dbo.UFPaidRebirthState WHERE ChaNum=@ChaNum AND UserNum<>@UserNum)
   RAISERROR(''Rebirth state ownership differs.'',16,1);
  IF EXISTS(SELECT 1 FROM dbo.UFPaidRebirthLog WITH(UPDLOCK,HOLDLOCK) WHERE Operation=@Guid)
  BEGIN
   IF @Mode=0 OR NOT EXISTS(SELECT 1 FROM dbo.UFPaidRebirthLog WHERE Operation=@Guid
      AND UserNum=@UserNum AND ChaNum=@ChaNum AND RoundNum=@Round+1)
    RAISERROR(''Operation ownership differs.'',16,1);
   SELECT @CurrentRound=RoundNum,@ExtraStats=ExtraStats,@ExtraSkills=ExtraSkills,
    @Points=PointsAfter,@Online=OnlinePoints FROM dbo.UFPaidRebirthLog WHERE Operation=@Guid;
   SET @Level=200;SET @Replay=1;
  END
  ELSE
  BEGIN
   IF @Mode=2 SET @Result=6;
   ELSE IF @Level<>260 SET @Result=2;
   ELSE IF @CurrentRound>=20 SET @Result=3;
   ELSE IF @CurrentRound<>@Round OR @Snapshot=0 SET @Result=6;
   IF @Result=0
   BEGIN
    SET @SQL=N''SELECT @P=CONVERT(bigint,UserPoint),@O=CONVERT(bigint,UserPoint2) FROM ''+@Wallet+
      N'' WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@U;'';
    SET @Points=NULL;SET @Online=NULL;
    EXEC sys.sp_executesql @SQL,N''@U int,@P bigint OUTPUT,@O bigint OUTPUT'',@U=@UserNum,@P=@Points OUTPUT,@O=@Online OUTPUT;
    IF @Points IS NULL OR @Online IS NULL OR @Points<0 OR @Points>2147483647 OR @Online<0 OR @Online>2147483647
     RAISERROR(''Invalid account wallet.'',16,1);
    IF @Points<50 SET @Result=5;
   END;
   IF @Result=0 AND @Mode=1
   BEGIN
    IF CONVERT(bigint,@StatsRemain)+60*CONVERT(bigint,@StatsPerLevel)>65535 OR
       @SkillPoint+60*CONVERT(bigint,@SkillsPerLevel)>4294967295 OR
       @ExtraStats+60*CONVERT(bigint,@StatsPerLevel)>2147483647 OR
       @ExtraSkills+60*CONVERT(bigint,@SkillsPerLevel)>4294967295
     RAISERROR(''Point budget overflow.'',16,1);
    SET @SQL=N''UPDATE ''+@Wallet+N'' SET UserPoint=UserPoint-50 WHERE UserNum=@U AND UserPoint>=50; SET @N=@@ROWCOUNT;'';
    EXEC sys.sp_executesql @SQL,N''@U int,@N int OUTPUT'',@U=@UserNum,@N=@Changed OUTPUT;
    IF @Changed<>1 RAISERROR(''Wallet update failed.'',16,1);
    DECLARE @AfterPoints bigint,@AfterOnline bigint;
    SET @SQL=N''SELECT @P=CONVERT(bigint,UserPoint),@O=CONVERT(bigint,UserPoint2) FROM ''+@Wallet+N'' WHERE UserNum=@U;'';
    EXEC sys.sp_executesql @SQL,N''@U int,@P bigint OUTPUT,@O bigint OUTPUT'',@U=@UserNum,@P=@AfterPoints OUTPUT,@O=@AfterOnline OUTPUT;
    IF @AfterPoints IS NULL OR @AfterOnline IS NULL OR @AfterPoints<>@Points-50 OR @AfterOnline<>@Online
     RAISERROR(''Wallet trigger changed the debit.'',16,1);
    UPDATE dbo.ChaInfo SET ChaLevel=200,ChaExp=0,ChaReExp=0
     WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND ChaDeleted=0 AND ChaLevel=260;
    IF @@ROWCOUNT<>1 RAISERROR(''Character changed.'',16,1);
    SET @CurrentRound=@CurrentRound+1;
    SET @ExtraStats=@ExtraStats+60*@StatsPerLevel;
    SET @ExtraSkills=@ExtraSkills+60*CONVERT(bigint,@SkillsPerLevel);
    IF @CurrentRound=1
     INSERT dbo.UFPaidRebirthState(ChaNum,UserNum,RoundNum,ExtraStats,ExtraSkills,UpdatedAt)
      VALUES(@ChaNum,@UserNum,1,@ExtraStats,@ExtraSkills,GETDATE());
    ELSE
     UPDATE dbo.UFPaidRebirthState SET RoundNum=@CurrentRound,ExtraStats=@ExtraStats,
      ExtraSkills=@ExtraSkills,UpdatedAt=GETDATE() WHERE ChaNum=@ChaNum AND UserNum=@UserNum AND RoundNum=@Round;
    IF @@ROWCOUNT<>1 RAISERROR(''Rebirth revision changed.'',16,1);
    INSERT dbo.UFPaidRebirthLog(Operation,UserNum,ChaNum,RoundNum,FromLevel,ToLevel,Cost,
      PointsBefore,PointsAfter,OnlinePoints,ExtraStats,ExtraSkills,CreatedAt)
     VALUES(@Guid,@UserNum,@ChaNum,@CurrentRound,260,200,50,@Points,@Points-50,@Online,@ExtraStats,@ExtraSkills,GETDATE());
    SET @Points=@Points-50;SET @Level=200;
   END;
  END;
  COMMIT;
 END TRY
 BEGIN CATCH
  IF @@TRANCOUNT>0 ROLLBACK;
  SET @Result=7;
 END CATCH;
 IF @Locked=1 EXEC sys.sp_releaseapplock @Resource=@Resource,@LockOwner=''Session'';
 SELECT @Result AS Result,@CurrentRound AS RoundNum,@ExtraStats AS ExtraStats,@ExtraSkills AS ExtraSkills,
  ISNULL(@Points,0) AS Premium,ISNULL(@Online,0) AS OnlinePoints,@Level AS Level,@Replay AS WasReplay;
END;';
DECLARE @Definition nvarchar(max);SET @Definition=OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_UFPaidRebirth'));
SET @Definition=REPLACE(LTRIM(RTRIM(REPLACE(@Definition,NCHAR(13),N''))),N'CREATE PROCEDURE dbo.sp_UFPaidRebirth',N'ALTER PROCEDURE dbo.sp_UFPaidRebirth');
SET @Expected20=LTRIM(RTRIM(REPLACE(@Expected20,NCHAR(13),N'')));
IF @Definition IS NULL OR @Definition COLLATE Latin1_General_BIN2<>@Expected20 COLLATE Latin1_General_BIN2 OR @Definition NOT LIKE N'%UF_PAID_REBIRTH_CAP20_V1%' OR @Definition NOT LIKE N'%@Round>=20%' OR @Definition NOT LIKE N'%@CurrentRound>=20%'
BEGIN RAISERROR('Rebirth20 verify: procedure is not the cap20 version.',16,1);RETURN;END;
IF NOT EXISTS(SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.UFPaidRebirthState') AND name=N'CK_UFPaidRebirthState_Round20' AND is_disabled=0 AND is_not_trusted=0)
 OR NOT EXISTS(SELECT 1 FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID(N'dbo.UFPaidRebirthLog') AND name=N'CK_UFPaidRebirthLog_Round20' AND is_disabled=0 AND is_not_trusted=0)
BEGIN RAISERROR('Rebirth20 verify: trusted round20 constraints are missing.',16,1);RETURN;END;
DECLARE @RoundChecks TABLE(Expression nvarchar(max),Disabled bit,Untrusted bit);
INSERT @RoundChecks SELECT UPPER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),NCHAR(9),N''),NCHAR(13),N''),NCHAR(10),N'')),is_disabled,is_not_trusted
 FROM sys.check_constraints WHERE parent_object_id IN(OBJECT_ID(N'dbo.UFPaidRebirthState'),OBJECT_ID(N'dbo.UFPaidRebirthLog')) AND definition LIKE N'%RoundNum%';
IF (SELECT COUNT(*) FROM @RoundChecks)<>2 OR EXISTS(SELECT 1 FROM @RoundChecks WHERE Disabled=1 OR Untrusted=1 OR Expression NOT IN(N'ROUNDNUM>=1ANDROUNDNUM<=20',N'ROUNDNUMBETWEEN1AND20'))
BEGIN RAISERROR('Rebirth20 verify: round constraint expressions differ from cap20.',16,1);RETURN;END;
EXEC(N'IF (SELECT COUNT(*) FROM dbo.UFPaidRebirthConfig)<>1 OR NOT EXISTS(SELECT 1 FROM dbo.UFPaidRebirthConfig WHERE ConfigKey=1 AND ContractVersion=1 AND UserDatabase=N''RanUser'') RAISERROR(''Rebirth20 verify: wallet binding differs.'',16,1);
SELECT ConfigKey,ContractVersion,UserDatabase FROM dbo.UFPaidRebirthConfig;
SELECT COUNT_BIG(*) AS StateRows,MIN(RoundNum) AS MinRound,MAX(RoundNum) AS MaxRound FROM dbo.UFPaidRebirthState;
SELECT COUNT_BIG(*) AS ReceiptRows,MIN(RoundNum) AS MinReceiptRound,MAX(RoundNum) AS MaxReceiptRound FROM dbo.UFPaidRebirthLog;
SELECT ChaNum,RoundNum AS InvalidRound,ExtraStats,ExtraSkills FROM dbo.UFPaidRebirthState WHERE RoundNum NOT BETWEEN 1 AND 20 OR ExtraStats<0 OR ExtraSkills NOT BETWEEN 0 AND 4294967295;
SELECT ChaNum,RoundNum AS InvalidReceiptRound,Cost,FromLevel,ToLevel FROM dbo.UFPaidRebirthLog WHERE RoundNum NOT BETWEEN 1 AND 20 OR Cost<>50 OR FromLevel<>260 OR ToLevel<>200 OR PointsBefore-PointsAfter<>50;');
SELECT name,definition,is_disabled,is_not_trusted FROM sys.check_constraints WHERE name IN(N'CK_UFPaidRebirthState_Round20',N'CK_UFPaidRebirthLog_Round20');
SELECT N'CAP20_SCHEMA_AND_PROCEDURE_VERIFIED' AS Result,20 AS RoundLimit;
