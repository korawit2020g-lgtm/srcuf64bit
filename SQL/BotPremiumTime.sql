-- Run manually in the GAME database. This script is not executed by the client.
-- Premium is a separate account license: its UTC expiry continues while offline.
-- Normal BotAccountTime/free/paid balances are not changed by this migration.
IF OBJECT_ID('dbo.BotPremiumTime','U') IS NULL
 CREATE TABLE dbo.BotPremiumTime (
  UserNum int NOT NULL PRIMARY KEY,
  ExpiresAtUTC datetime NOT NULL,
  UpdatedAtUTC datetime NOT NULL DEFAULT(GETUTCDATE())
 );
GO
IF OBJECT_ID('dbo.sp_BotPremiumTime','P') IS NULL
 EXEC('CREATE PROCEDURE dbo.sp_BotPremiumTime AS RETURN');
GO
ALTER PROCEDURE dbo.sp_BotPremiumTime
 @Mode int, -- 0=query, 1=extend by seconds; encoded result is remaining+1
 @UserNum int,
 @Seconds int,
 @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @UserNum<=0 OR @Seconds<0 OR @Mode NOT IN (0,1) RETURN;
 IF @Mode=1 AND (@Seconds<=0 OR @Seconds>31536000) RETURN;
 DECLARE @Now datetime, @Expiry datetime, @Base datetime, @Remaining int;
 BEGIN TRAN;
 SELECT @Expiry=ExpiresAtUTC FROM dbo.BotPremiumTime WITH(UPDLOCK,HOLDLOCK)
  WHERE UserNum=@UserNum;
 SET @Now=GETUTCDATE(); -- Sample after taking the lock, not before a possible DB wait.
 IF @Mode=1
 BEGIN
  SET @Base=CASE WHEN @Expiry IS NULL OR @Expiry<@Now THEN @Now ELSE @Expiry END;
  IF DATEDIFF(second,@Now,@Base)>31536000-@Seconds
  BEGIN ROLLBACK; RETURN; END;
  IF @Expiry IS NULL
   INSERT dbo.BotPremiumTime(UserNum,ExpiresAtUTC,UpdatedAtUTC)
    VALUES(@UserNum,DATEADD(second,@Seconds,@Base),@Now);
  ELSE
   UPDATE dbo.BotPremiumTime SET ExpiresAtUTC=DATEADD(second,@Seconds,@Base),
    UpdatedAtUTC=@Now WHERE UserNum=@UserNum;
  SET @Expiry=DATEADD(second,@Seconds,@Base);
 END;
 SET @Remaining=CASE WHEN @Expiry IS NULL OR @Expiry<=@Now THEN 0
  ELSE DATEDIFF(second,@Now,@Expiry) END;
 SET @Result=@Remaining+1; -- ODBC failure (zero) cannot grant a license.
 COMMIT;
END;
GO
