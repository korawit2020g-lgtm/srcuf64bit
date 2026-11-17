/* Upgrade the existing paid-rebirth feature only. SQL Server 2005 compatible.
   Stop every writer/Field using RanGame1 and back up RanGame1 before running.
   Run this entire file in normal SSMS; no SQLCMD Mode is required.
   Does not reset characters, state, receipts, wallet, or database binding. */
USE [RanGame1];
SET NOCOUNT ON;
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 10000;
IF DB_NAME()<>N'RanGame1' OR @@TRANCOUNT<>0
BEGIN RAISERROR('Rebirth20: select RanGame1 and finish existing transactions.',16,1);RETURN;END;
IF DB_ID(N'RanUser') IS NULL OR OBJECT_ID(N'[RanUser].dbo.UserInfo',N'U') IS NULL
BEGIN RAISERROR('Rebirth20: the configured RanUser wallet database is missing.',16,1);RETURN;END;
IF OBJECT_ID(N'dbo.ChaInfo',N'U') IS NULL OR
   OBJECT_ID(N'dbo.UFPaidRebirthConfig',N'U') IS NULL OR
   OBJECT_ID(N'dbo.UFPaidRebirthState',N'U') IS NULL OR
   OBJECT_ID(N'dbo.UFPaidRebirthLog',N'U') IS NULL OR
   OBJECT_ID(N'dbo.sp_UFPaidRebirth',N'P') IS NULL
BEGIN RAISERROR('Rebirth20: existing paid-rebirth installation is incomplete; no upgrade applied.',16,1);RETURN;END;
IF COL_LENGTH(N'dbo.ChaInfo',N'ChaNum') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'UserNum') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaDeleted') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaLevel') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaExp') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaReExp') IS NULL
 OR COL_LENGTH(N'dbo.ChaInfo',N'ChaDex') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaIntel') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaStrong') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaPower') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaSpirit') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaStrength') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaStRemain') IS NULL OR COL_LENGTH(N'dbo.ChaInfo',N'ChaSkillPoint') IS NULL
 OR COL_LENGTH(N'[RanUser].dbo.UserInfo',N'UserNum') IS NULL OR COL_LENGTH(N'[RanUser].dbo.UserInfo',N'UserPoint') IS NULL OR COL_LENGTH(N'[RanUser].dbo.UserInfo',N'UserPoint2') IS NULL
BEGIN RAISERROR('Rebirth20: native character or wallet columns are missing.',16,1);RETURN;END;
DECLARE @Expected10 nvarchar(max),@Expected20 nvarchar(max),@Actual nvarchar(max);
SET @Expected10=N'ALTER PROCEDURE dbo.sp_UFPaidRebirth
 @UserNum int,@ChaNum int,@Operation varchar(36),@Mode int,@Round int,
 @Dex int,@Intel int,@Strong int,@Power int,@Spirit int,@Strength int,
 @StatsRemain int,@SkillPoint bigint,@StatsPerLevel int,@SkillsPerLevel int,
 @UserDatabase sysname,@UserServer sysname
AS
BEGIN
 -- UF_PAID_REBIRTH_V1
 SET NOCOUNT ON;SET XACT_ABORT ON;
 DECLARE @Result int,@CurrentRound int,@ExtraStats int,@ExtraSkills bigint,
  @Points bigint,@Online bigint,@Level int,@Replay int,@Lock int,@Locked bit,
  @SQL nvarchar(max),@Wallet nvarchar(776),@Guid uniqueidentifier,@Snapshot bit,
  @Owner int,@Resource nvarchar(128),@Changed int;
 SELECT @Result=0,@CurrentRound=0,@ExtraStats=0,@ExtraSkills=0,@Points=0,@Online=0,
  @Level=0,@Replay=0,@Locked=0,@Snapshot=0;
 SET @Resource=N''UFRebirth.Character.''+CONVERT(nvarchar(20),@ChaNum);
 BEGIN TRY
  IF @UserNum<=0 OR @ChaNum<=0 OR @Mode NOT IN(0,1,2) OR @Round<0 OR @Round>=10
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
   ELSE IF @CurrentRound>=10 SET @Result=3;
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
SET @Expected20=N'ALTER PROCEDURE dbo.sp_UFPaidRebirth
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

DECLARE @LockResult int,@Locked bit,@StateCheck sysname,@LogCheck sysname,@SQL nvarchar(max);
SET @Locked=0;
BEGIN TRY
    EXEC @LockResult=sys.sp_getapplock @Resource=N'UFRebirth.CapUpgrade',@LockMode='Exclusive',@LockOwner='Session',@LockTimeout=10000;
    IF @LockResult<0 RAISERROR('Rebirth20: another upgrade is running.',16,1);
    SET @Locked=1;
    BEGIN TRANSACTION;
    -- Block native operations before inspecting or changing either cap.
    DECLARE @Count bigint;
    SELECT @Count=COUNT_BIG(*) FROM dbo.UFPaidRebirthState WITH(TABLOCKX,HOLDLOCK);
    SELECT @Count=COUNT_BIG(*) FROM dbo.UFPaidRebirthLog WITH(TABLOCKX,HOLDLOCK);
    DECLARE @Columns TABLE(ObjectName sysname,ColumnName sysname,TypeID int,MaxLength int);
    INSERT @Columns SELECT N'UFPaidRebirthConfig',N'ConfigKey',56,4 UNION ALL SELECT N'UFPaidRebirthConfig',N'ContractVersion',56,4 UNION ALL SELECT N'UFPaidRebirthConfig',N'UserDatabase',231,256
    UNION ALL SELECT N'UFPaidRebirthState',N'ChaNum',56,4 UNION ALL SELECT N'UFPaidRebirthState',N'UserNum',56,4 UNION ALL SELECT N'UFPaidRebirthState',N'RoundNum',56,4
    UNION ALL SELECT N'UFPaidRebirthState',N'ExtraStats',56,4 UNION ALL SELECT N'UFPaidRebirthState',N'ExtraSkills',127,8 UNION ALL SELECT N'UFPaidRebirthState',N'UpdatedAt',61,8
    UNION ALL SELECT N'UFPaidRebirthLog',N'Operation',36,16 UNION ALL SELECT N'UFPaidRebirthLog',N'UserNum',56,4 UNION ALL SELECT N'UFPaidRebirthLog',N'ChaNum',56,4
    UNION ALL SELECT N'UFPaidRebirthLog',N'RoundNum',56,4 UNION ALL SELECT N'UFPaidRebirthLog',N'FromLevel',56,4 UNION ALL SELECT N'UFPaidRebirthLog',N'ToLevel',56,4
    UNION ALL SELECT N'UFPaidRebirthLog',N'Cost',56,4 UNION ALL SELECT N'UFPaidRebirthLog',N'PointsBefore',127,8 UNION ALL SELECT N'UFPaidRebirthLog',N'PointsAfter',127,8
    UNION ALL SELECT N'UFPaidRebirthLog',N'OnlinePoints',127,8 UNION ALL SELECT N'UFPaidRebirthLog',N'ExtraStats',56,4 UNION ALL SELECT N'UFPaidRebirthLog',N'ExtraSkills',127,8 UNION ALL SELECT N'UFPaidRebirthLog',N'CreatedAt',61,8;
    IF EXISTS(SELECT 1 FROM @Columns e LEFT JOIN sys.columns c ON c.object_id=OBJECT_ID(N'dbo.'+e.ObjectName) AND c.name=e.ColumnName
        WHERE c.column_id IS NULL OR c.system_type_id<>e.TypeID OR c.max_length<>e.MaxLength OR c.is_nullable<>0)
       OR EXISTS(SELECT ObjectName FROM @Columns e GROUP BY ObjectName
            HAVING COUNT(*)<>(SELECT COUNT(*) FROM sys.columns c WHERE c.object_id=OBJECT_ID(N'dbo.'+e.ObjectName)))
        RAISERROR('Rebirth20: unknown paid-rebirth table schema; no upgrade applied.',16,1);
    IF (SELECT COUNT(*) FROM dbo.UFPaidRebirthConfig)<>1 OR NOT EXISTS(SELECT 1 FROM dbo.UFPaidRebirthConfig WHERE ConfigKey=1 AND ContractVersion=1 AND UserDatabase=N'RanUser')
        RAISERROR('Rebirth20: existing USER database binding differs; it will not be changed.',16,1);
    IF NOT EXISTS(SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.UFPaidRebirthState') AND i.is_primary_key=1
        AND (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ChaNum'))
       OR NOT EXISTS(SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.UFPaidRebirthLog') AND i.is_primary_key=1
        AND (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=1
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'Operation'))
       OR NOT EXISTS(SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.UFPaidRebirthLog') AND i.is_unique=1
        AND (SELECT COUNT(*) FROM sys.index_columns k WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal>0)=2
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=1 AND c.name=N'ChaNum')
        AND EXISTS(SELECT 1 FROM sys.index_columns k JOIN sys.columns c ON c.object_id=k.object_id AND c.column_id=k.column_id WHERE k.object_id=i.object_id AND k.index_id=i.index_id AND k.key_ordinal=2 AND c.name=N'RoundNum'))
        RAISERROR('Rebirth20: required identity/receipt indexes differ.',16,1);
    DECLARE @Checks TABLE(ParentID int,Name sysname,Expression nvarchar(max),Disabled bit,Untrusted bit);
    INSERT @Checks SELECT parent_object_id,name,
        UPPER(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(definition,N'[',N''),N']',N''),N'(',N''),N')',N''),N' ',N''),NCHAR(9),N''),NCHAR(13),N''),NCHAR(10),N'')),is_disabled,is_not_trusted
        FROM sys.check_constraints WHERE parent_object_id IN(OBJECT_ID(N'dbo.UFPaidRebirthState'),OBJECT_ID(N'dbo.UFPaidRebirthLog'))
            AND definition LIKE N'%RoundNum%';
    IF EXISTS(SELECT 1 FROM sys.check_constraints WHERE parent_object_id IN(OBJECT_ID(N'dbo.UFPaidRebirthConfig'),OBJECT_ID(N'dbo.UFPaidRebirthState'),OBJECT_ID(N'dbo.UFPaidRebirthLog')) AND (is_disabled=1 OR is_not_trusted=1))
        RAISERROR('Rebirth20: an existing feature constraint is disabled or untrusted.',16,1);
    IF (SELECT COUNT(*) FROM @Checks)<>2 OR
       (SELECT COUNT(*) FROM @Checks WHERE ParentID=OBJECT_ID(N'dbo.UFPaidRebirthState'))<>1 OR
       (SELECT COUNT(*) FROM @Checks WHERE ParentID=OBJECT_ID(N'dbo.UFPaidRebirthLog'))<>1 OR
       EXISTS(SELECT 1 FROM @Checks WHERE Disabled=1 OR Untrusted=1 OR Expression NOT IN
            (N'ROUNDNUM>=1ANDROUNDNUM<=10',N'ROUNDNUM>=1ANDROUNDNUM<=20',N'ROUNDNUMBETWEEN1AND10',N'ROUNDNUMBETWEEN1AND20'))
        RAISERROR('Rebirth20: unknown, disabled or untrusted round constraints; no upgrade applied.',16,1);
    IF EXISTS(SELECT 1 FROM dbo.UFPaidRebirthState WHERE RoundNum NOT BETWEEN 1 AND 20 OR ExtraStats<0 OR ExtraSkills NOT BETWEEN 0 AND 4294967295)
       OR EXISTS(SELECT 1 FROM dbo.UFPaidRebirthLog WHERE RoundNum NOT BETWEEN 1 AND 20 OR FromLevel<>260 OR ToLevel<>200 OR Cost<>50 OR PointsBefore-PointsAfter<>50)
        RAISERROR('Rebirth20: invalid existing state or receipt data; no upgrade applied.',16,1);
    SET @Actual=LTRIM(RTRIM(REPLACE(OBJECT_DEFINITION(OBJECT_ID(N'dbo.sp_UFPaidRebirth')),NCHAR(13),N'')));
    SET @Actual=REPLACE(@Actual,N'CREATE PROCEDURE dbo.sp_UFPaidRebirth',N'ALTER PROCEDURE dbo.sp_UFPaidRebirth');
    SET @Expected10=LTRIM(RTRIM(REPLACE(@Expected10,NCHAR(13),N'')));
    SET @Expected20=LTRIM(RTRIM(REPLACE(@Expected20,NCHAR(13),N'')));
    IF @Actual IS NULL OR (@Actual COLLATE Latin1_General_BIN2<>@Expected10 COLLATE Latin1_General_BIN2 AND @Actual COLLATE Latin1_General_BIN2<>@Expected20 COLLATE Latin1_General_BIN2)
        RAISERROR('Rebirth20: procedure differs from the reviewed V1/cap20 implementation; preserve and review custom changes.',16,1);
    IF OBJECT_ID(N'dbo.CK_UFPaidRebirthState_Round20',N'C') IS NOT NULL AND NOT EXISTS(SELECT 1 FROM @Checks WHERE Name=N'CK_UFPaidRebirthState_Round20' AND ParentID=OBJECT_ID(N'dbo.UFPaidRebirthState'))
        RAISERROR('Rebirth20: target state constraint name is already used elsewhere.',16,1);
    IF OBJECT_ID(N'dbo.CK_UFPaidRebirthLog_Round20',N'C') IS NOT NULL AND NOT EXISTS(SELECT 1 FROM @Checks WHERE Name=N'CK_UFPaidRebirthLog_Round20' AND ParentID=OBJECT_ID(N'dbo.UFPaidRebirthLog'))
        RAISERROR('Rebirth20: target log constraint name is already used elsewhere.',16,1);
    SELECT @StateCheck=Name FROM @Checks WHERE ParentID=OBJECT_ID(N'dbo.UFPaidRebirthState');
    SELECT @LogCheck=Name FROM @Checks WHERE ParentID=OBJECT_ID(N'dbo.UFPaidRebirthLog');
    SET @SQL=N'ALTER TABLE dbo.UFPaidRebirthState DROP CONSTRAINT '+QUOTENAME(@StateCheck)+N'; ALTER TABLE dbo.UFPaidRebirthState WITH CHECK ADD CONSTRAINT CK_UFPaidRebirthState_Round20 CHECK(RoundNum BETWEEN 1 AND 20); ALTER TABLE dbo.UFPaidRebirthState CHECK CONSTRAINT CK_UFPaidRebirthState_Round20;';
    EXEC sys.sp_executesql @SQL;
    SET @SQL=N'ALTER TABLE dbo.UFPaidRebirthLog DROP CONSTRAINT '+QUOTENAME(@LogCheck)+N'; ALTER TABLE dbo.UFPaidRebirthLog WITH CHECK ADD CONSTRAINT CK_UFPaidRebirthLog_Round20 CHECK(RoundNum BETWEEN 1 AND 20); ALTER TABLE dbo.UFPaidRebirthLog CHECK CONSTRAINT CK_UFPaidRebirthLog_Round20;';
    EXEC sys.sp_executesql @SQL;
    IF @Actual COLLATE Latin1_General_BIN2<>@Expected20 COLLATE Latin1_General_BIN2 EXEC sys.sp_executesql @Expected20;
    COMMIT TRANSACTION;
    EXEC sys.sp_releaseapplock @Resource=N'UFRebirth.CapUpgrade',@LockOwner='Session';SET @Locked=0;
    SELECT N'REBIRTH_CAP20_UPGRADE_COMPLETE' AS Result,DB_NAME() AS GameDatabase,N'RanUser' AS PreservedUserDatabase,20 AS RoundLimit,260 AS RequiredLevel,200 AS ResetLevel,50 AS TopUpCost;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
    IF @Locked=1 EXEC sys.sp_releaseapplock @Resource=N'UFRebirth.CapUpgrade',@LockOwner='Session';
    DECLARE @Error nvarchar(2048);SET @Error=ERROR_MESSAGE();
    RAISERROR('%s',16,1,@Error);RETURN;
END CATCH;
