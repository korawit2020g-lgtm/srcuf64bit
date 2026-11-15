IF COL_LENGTH('dbo.GuildInfo','ClubWarPointHalf') IS NULL ALTER TABLE dbo.GuildInfo ADD ClubWarPointHalf int NOT NULL DEFAULT(0);
IF COL_LENGTH('dbo.GuildInfo','TyrannyPointHalf') IS NULL ALTER TABLE dbo.GuildInfo ADD TyrannyPointHalf int NOT NULL DEFAULT(0);
IF COL_LENGTH('dbo.GuildInfo','EmperiumPointHalf') IS NULL ALTER TABLE dbo.GuildInfo ADD EmperiumPointHalf int NOT NULL DEFAULT(0);
GO
IF OBJECT_ID('dbo.GuildEventScoreHistory','U') IS NULL CREATE TABLE dbo.GuildEventScoreHistory(EventType int NOT NULL,EventKey bigint NOT NULL,GuNum int NOT NULL,RankNo int NOT NULL,PointHalf int NOT NULL,Kills int NOT NULL,Deaths int NOT NULL,CreatedAt datetime NOT NULL DEFAULT(GETDATE()),PRIMARY KEY(EventType,EventKey,GuNum));
GO
IF OBJECT_ID('dbo.CK_GuildEventScoreHistory_Rank','C') IS NOT NULL ALTER TABLE dbo.GuildEventScoreHistory DROP CONSTRAINT CK_GuildEventScoreHistory_Rank;
IF OBJECT_ID('dbo.CK_GuildEventScoreHistory_Point','C') IS NOT NULL ALTER TABLE dbo.GuildEventScoreHistory DROP CONSTRAINT CK_GuildEventScoreHistory_Point;
ALTER TABLE dbo.GuildEventScoreHistory ADD CONSTRAINT CK_GuildEventScoreHistory_Rank CHECK(RankNo BETWEEN 0 AND 10);
ALTER TABLE dbo.GuildEventScoreHistory ADD CONSTRAINT CK_GuildEventScoreHistory_Point CHECK(PointHalf BETWEEN 1 AND 100);
GO
IF OBJECT_ID('dbo.sp_GuildEventScore_Add','P') IS NOT NULL DROP PROCEDURE dbo.sp_GuildEventScore_Add;
GO
CREATE PROCEDURE dbo.sp_GuildEventScore_Add @EventType int,@EventKey bigint,@GuNum int,@RankNo int,@PointHalf int,@Kills int,@Deaths int,@TotalHalf int OUTPUT AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON; SET @TotalHalf=-1;
 IF @EventType NOT IN(1,2,3) OR @RankNo NOT BETWEEN 0 AND 10 OR @PointHalf NOT BETWEEN 1 AND 100 OR @GuNum<=0 RETURN;
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.GuildEventScoreHistory WITH(UPDLOCK,HOLDLOCK) WHERE EventType=@EventType AND EventKey=@EventKey AND GuNum=@GuNum)
 BEGIN
  INSERT dbo.GuildEventScoreHistory(EventType,EventKey,GuNum,RankNo,PointHalf,Kills,Deaths) VALUES(@EventType,@EventKey,@GuNum,@RankNo,@PointHalf,@Kills,@Deaths);
  UPDATE dbo.GuildInfo SET ClubWarPointHalf=ClubWarPointHalf+CASE WHEN @EventType=1 THEN @PointHalf ELSE 0 END,TyrannyPointHalf=TyrannyPointHalf+CASE WHEN @EventType=2 THEN @PointHalf ELSE 0 END,EmperiumPointHalf=EmperiumPointHalf+CASE WHEN @EventType=3 THEN @PointHalf ELSE 0 END WHERE GuNum=@GuNum;
 END
 SELECT @TotalHalf=CASE @EventType WHEN 1 THEN ClubWarPointHalf WHEN 2 THEN TyrannyPointHalf WHEN 3 THEN EmperiumPointHalf END FROM dbo.GuildInfo WHERE GuNum=@GuNum;
 COMMIT;
END
GO
