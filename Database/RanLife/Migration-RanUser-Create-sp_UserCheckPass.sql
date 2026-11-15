/* Run manually in RanUser while ServerAgent is stopped.
   Restores the legacy second-password contract used before character entry.
   Does not change any account or password value. SQL Server 2008 compatible. */
USE [RanUser];
GO
SET NOCOUNT ON;
SET XACT_ABORT ON;

IF OBJECT_ID(N'dbo.UserInfo',N'U') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserNum') IS NULL
   OR COL_LENGTH(N'dbo.UserInfo',N'UserSA') IS NULL
BEGIN
    RAISERROR('RanUser.dbo.UserInfo(UserNum,UserSA) is required; no changes made.',16,1);
    RETURN;
END;

IF OBJECT_ID(N'dbo.sp_UserCheckPass') IS NULL
    EXEC(N'CREATE PROCEDURE dbo.sp_UserCheckPass AS RETURN 0;');
ELSE IF OBJECT_ID(N'dbo.sp_UserCheckPass',N'P') IS NULL
BEGIN
    RAISERROR('dbo.sp_UserCheckPass exists but is not a stored procedure; no changes made.',16,1);
    RETURN;
END;

EXEC(N'ALTER PROCEDURE dbo.sp_UserCheckPass
    @UserNum int,
    @UserSA varchar(25),
    @nReturn int OUTPUT
AS
BEGIN
    SET NOCOUNT ON;
    SET @nReturn=1;

    IF EXISTS
    (
        SELECT 1
        FROM dbo.UserInfo WITH (READCOMMITTEDLOCK)
        WHERE UserNum=@UserNum AND UserSA=@UserSA
    )
        SET @nReturn=0;
END;');

SELECT p.parameter_id,p.name,TYPE_NAME(p.system_type_id) AS DataType,
       p.max_length,p.is_output
FROM sys.parameters AS p
WHERE p.object_id=OBJECT_ID(N'dbo.sp_UserCheckPass',N'P')
ORDER BY p.parameter_id;

SELECT CASE WHEN OBJECT_ID(N'dbo.sp_UserCheckPass',N'P') IS NOT NULL
 AND (SELECT COUNT(*) FROM sys.parameters
      WHERE object_id=OBJECT_ID(N'dbo.sp_UserCheckPass',N'P'))=3
 AND EXISTS(SELECT 1 FROM sys.parameters
            WHERE object_id=OBJECT_ID(N'dbo.sp_UserCheckPass',N'P')
              AND parameter_id=3 AND system_type_id=56 AND is_output=1)
 THEN N'PASS_SP_USERCHECKPASS_CREATED'
 ELSE N'FAIL_SP_USERCHECKPASS_SIGNATURE'
 END AS MigrationResult;
GO

