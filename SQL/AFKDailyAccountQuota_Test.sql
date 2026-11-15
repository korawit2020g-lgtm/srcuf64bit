-- Run AFTER installing AFKDailyAccountQuota.sql in a TEST game database.
-- All test rows are rolled back. No real player accounts are used.
SET NOCOUNT ON;
SET XACT_ABORT ON;
BEGIN TRAN;
BEGIN TRY
 DECLARE @r int,@claim int,@day int;
 SET @day=CONVERT(int,CONVERT(char(8),GETDATE(),112));
 IF EXISTS(SELECT 1 FROM dbo.AFKDailyAccountQuota WHERE UserNum IN(2147483600,2147483601))
  RAISERROR('Test account numbers already exist; choose different IDs.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 0,2147483600,1,2,0,@r OUTPUT;
 IF @r<>1 RAISERROR('New account must have zero usage.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 1,2147483600,1,2,0,@claim OUTPUT;
 IF @claim<=0 RAISERROR('First reservation failed.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 1,2147483600,2,2,0,@r OUTPUT;
 IF @r<=0 RAISERROR('Second character reservation failed.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 1,2147483600,3,2,0,@r OUTPUT;
 IF @r<>0 RAISERROR('Shared account quota was exceeded.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 0,2147483600,3,2,0,@r OUTPUT;
 IF @r<>3 RAISERROR('Status did not report two used rounds.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 2,2147483600,2,2,@claim,@r OUTPUT;
 IF @r<>-1 RAISERROR('Another character refunded a claim.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 2,2147483600,1,2,@claim,@r OUTPUT;
 IF @r<>1 RAISERROR('Refund failed.',16,1);
 EXEC dbo.sp_AFKDailyAccountQuota 2,2147483600,1,2,@claim,@r OUTPUT;
 EXEC dbo.sp_AFKDailyAccountQuota 0,2147483600,1,2,0,@r OUTPUT;
 IF @r<>2 RAISERROR('Repeated refund changed the counter.',16,1);
 INSERT dbo.AFKDailyAccountQuota(UserNum,DayKey,UsedRounds) VALUES(2147483601,20000101,2);
 EXEC dbo.sp_AFKDailyAccountQuota 0,2147483601,4,2,0,@r OUTPUT;
 IF @r<>1 RAISERROR('Previous day usage affected today.',16,1);
 ROLLBACK;
 PRINT 'PASS: account sharing, exhaustion, refund ownership/idempotency, day isolation.';
END TRY
BEGIN CATCH
 IF @@TRANCOUNT>0 ROLLBACK;
 DECLARE @message nvarchar(4000);
 SET @message=ERROR_MESSAGE();
 RAISERROR('%s',16,1,@message);
END CATCH;
