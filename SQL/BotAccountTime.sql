-- Run in the GAME database used by ServerField (same DB as ChaInfo).
-- Free bot time resets per account at database-local midnight. Paid time carries over.
IF OBJECT_ID('dbo.BotAccountTime','U') IS NULL
CREATE TABLE dbo.BotAccountTime (
 UserNum int NOT NULL PRIMARY KEY,
 DayKey int NOT NULL,
 FreeUsedSeconds int NOT NULL DEFAULT(0),
 PaidSeconds int NOT NULL DEFAULT(0),
 UpdatedAt datetime NOT NULL DEFAULT(GETDATE()),
 CONSTRAINT CK_BotAccountTime_Free CHECK(FreeUsedSeconds>=0),
 CONSTRAINT CK_BotAccountTime_Paid CHECK(PaidSeconds>=0)
);
GO
IF OBJECT_ID('dbo.sp_BotAccountTime','P') IS NULL
 EXEC('CREATE PROCEDURE dbo.sp_BotAccountTime AS RETURN');
GO
ALTER PROCEDURE dbo.sp_BotAccountTime
 @Mode int,             -- 0=query, 1=consume, 2=add paid seconds
 @UserNum int,
 @Seconds int,
 @FreeLimit int,
 @Result int OUTPUT
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 SET @Result=-1;
 IF @UserNum<=0 OR @Seconds<0 OR @FreeLimit<=0 RETURN;

 DECLARE @DayKey int, @StoredDay int, @FreeUsed int, @Paid int,
         @FreeRemain int, @Need int, @UseFree int;
 SET @DayKey=CONVERT(int,CONVERT(char(8),GETDATE(),112));

 BEGIN TRAN;
 SELECT @StoredDay=DayKey,@FreeUsed=FreeUsedSeconds,@Paid=PaidSeconds
  FROM dbo.BotAccountTime WITH(UPDLOCK,HOLDLOCK) WHERE UserNum=@UserNum;

 IF @StoredDay IS NULL
 BEGIN
  INSERT dbo.BotAccountTime(UserNum,DayKey,FreeUsedSeconds,PaidSeconds)
   VALUES(@UserNum,@DayKey,0,0);
  SET @StoredDay=@DayKey; SET @FreeUsed=0; SET @Paid=0;
 END;

 IF @StoredDay<>@DayKey
 BEGIN
  SET @StoredDay=@DayKey; SET @FreeUsed=0;
  UPDATE dbo.BotAccountTime SET DayKey=@DayKey,FreeUsedSeconds=0,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END;

 IF @Mode=2
 BEGIN
  IF @Seconds<=0 OR @Paid>2147483646-@Seconds-@FreeLimit
  BEGIN ROLLBACK; RETURN; END;
  SET @Paid=@Paid+@Seconds;
  UPDATE dbo.BotAccountTime SET PaidSeconds=@Paid,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END
 ELSE IF @Mode=1
 BEGIN
  SET @FreeRemain=@FreeLimit-@FreeUsed;
  IF @FreeRemain<0 SET @FreeRemain=0;
  IF CONVERT(bigint,@FreeRemain)+CONVERT(bigint,@Paid)<@Seconds
  BEGIN SET @Result=-2; COMMIT; RETURN; END;

  SET @Need=@Seconds;
  SET @UseFree=CASE WHEN @FreeRemain<@Need THEN @FreeRemain ELSE @Need END;
  SET @FreeUsed=@FreeUsed+@UseFree;
  SET @Paid=@Paid-(@Need-@UseFree);
  UPDATE dbo.BotAccountTime
   SET FreeUsedSeconds=@FreeUsed,PaidSeconds=@Paid,UpdatedAt=GETDATE()
   WHERE UserNum=@UserNum;
 END
 ELSE IF @Mode<>0
 BEGIN ROLLBACK; RETURN; END;

 SET @FreeRemain=@FreeLimit-@FreeUsed;
 IF @FreeRemain<0 SET @FreeRemain=0;
 -- Encode remaining+1 so an ODBC failure returning zero can never grant time.
 SET @Result=@FreeRemain+@Paid+1;
 COMMIT;
END;
GO
