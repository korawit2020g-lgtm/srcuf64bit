-- Run in the GAME database used by ServerField (same DB as ChaInfo).
-- Shared across all characters, zones and field servers using this database.
IF OBJECT_ID('dbo.AFKDailyAccountQuota','U') IS NULL
CREATE TABLE dbo.AFKDailyAccountQuota (
 UserNum int NOT NULL, DayKey int NOT NULL, UsedRounds int NOT NULL DEFAULT(0),
 CONSTRAINT PK_AFKDailyAccountQuota PRIMARY KEY(UserNum,DayKey),
 CONSTRAINT CK_AFKDailyAccountQuota_Used CHECK(UsedRounds>=0)
);
GO
IF OBJECT_ID('dbo.AFKDailyClaim','U') IS NULL
CREATE TABLE dbo.AFKDailyClaim (
 ClaimID int IDENTITY(1,1) NOT NULL PRIMARY KEY,
 UserNum int NOT NULL, ChaNum int NOT NULL, DayKey int NOT NULL,
 Released bit NOT NULL DEFAULT(0), CreatedAt datetime NOT NULL DEFAULT(GETDATE())
);
GO
IF OBJECT_ID('dbo.sp_AFKDailyAccountQuota','P') IS NULL
 EXEC('CREATE PROCEDURE dbo.sp_AFKDailyAccountQuota AS RETURN');
GO
ALTER PROCEDURE dbo.sp_AFKDailyAccountQuota
 @Mode int, @UserNum int, @ChaNum int, @Limit int, @ClaimID int, @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @UserNum<=0 OR @ChaNum<=0 OR @Limit<1 OR @Limit>100000 RETURN;
 DECLARE @DayKey int, @Used int, @Released bit;
 SET @DayKey=CONVERT(int,CONVERT(char(8),GETDATE(),112));
 IF @Mode=0
 BEGIN
  -- Return used+1 so a failed ODBC call returning zero cannot grant access.
  SELECT @Used=UsedRounds FROM dbo.AFKDailyAccountQuota WHERE UserNum=@UserNum AND DayKey=@DayKey;
  SET @Result=ISNULL(@Used,0)+1;
  RETURN;
 END;
 IF @Mode NOT IN(1,2) RETURN;
 BEGIN TRAN;
 IF @Mode=2
 BEGIN
  SELECT @DayKey=DayKey,@Released=Released FROM dbo.AFKDailyClaim WITH(UPDLOCK,HOLDLOCK)
   WHERE ClaimID=@ClaimID AND UserNum=@UserNum AND ChaNum=@ChaNum;
  IF @Released=0
  BEGIN
   UPDATE dbo.AFKDailyAccountQuota SET UsedRounds=UsedRounds-1
    WHERE UserNum=@UserNum AND DayKey=@DayKey AND UsedRounds>0;
   UPDATE dbo.AFKDailyClaim SET Released=1 WHERE ClaimID=@ClaimID;
  END;
  IF @Released IS NOT NULL SET @Result=1;
 END
 ELSE
 BEGIN
  SELECT @Used=UsedRounds FROM dbo.AFKDailyAccountQuota WITH(UPDLOCK,HOLDLOCK)
   WHERE UserNum=@UserNum AND DayKey=@DayKey;
  IF @Used IS NULL
  BEGIN
   INSERT dbo.AFKDailyAccountQuota(UserNum,DayKey,UsedRounds) VALUES(@UserNum,@DayKey,0);
   SET @Used=0;
  END;
  IF @Used>=@Limit SET @Result=0;
  ELSE
  BEGIN
   INSERT dbo.AFKDailyClaim(UserNum,ChaNum,DayKey) VALUES(@UserNum,@ChaNum,@DayKey);
   SET @Result=CONVERT(int,SCOPE_IDENTITY());
   UPDATE dbo.AFKDailyAccountQuota SET UsedRounds=UsedRounds+1 WHERE UserNum=@UserNum AND DayKey=@DayKey;
  END;
 END;
 COMMIT;
END;
GO
