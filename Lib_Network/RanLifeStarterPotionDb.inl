// Included once after the existing RanLife SQL helpers. Game database only.
namespace
{
	bool RanLifeStarterPotionArguments(DWORD user, DWORD cha, DWORD fieldID,
		DWORD channel, const char* lease)
	{
		return user>=20050 && user<=20499 && cha==user &&
			fieldID<=0x7fffffffUL && channel<=0x7fffffffUL &&
			RanLifeLeaseTokenValid(lease) &&
			strcmp(lease,"00000000-0000-0000-0000-000000000000")!=0;
	}

	bool RanLifeStarterPotionExecute(SQLHSTMT statement, DWORD user, DWORD cha,
		DWORD fieldID, DWORD channel, const char* lease, bool finish, int& result)
	{
		result=-1;
		char query[768]={0};
		const char* procedure=finish ? "dbo.sp_FinishRanLifeStarterPotion" :
			"dbo.sp_ClaimRanLifeStarterPotion";
		_snprintf(query,sizeof(query)-1,
			"SET NOCOUNT ON; DECLARE @Token uniqueidentifier,@Result int; "
			"SET @Token=CONVERT(uniqueidentifier,?); SET @Result=-1; "
			"EXEC %s @UserNum=%u,@ChaNum=%u,@FieldServerID=%u,@Channel=%u,"
			"@LeaseToken=@Token,@Result=@Result OUTPUT; SELECT @Result;",
			procedure,user,cha,fieldID,channel);
		SQLRETURN status=::SQLPrepare(statement,(SQLCHAR*)query,SQL_NTS);
		RANLIFE_SQLLEN tokenLength=SQL_NTS;
		if (RanLifeSqlSuccess(status))
			status=::SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
				RANLIFE_LEASE_TOKEN_LENGTH-1,0,(SQLPOINTER)lease,
				RANLIFE_LEASE_TOKEN_LENGTH,&tokenLength);
		if (RanLifeSqlSuccess(status)) status=::SQLExecute(statement);
		if (RanLifeSqlSuccess(status)) status=::SQLFetch(statement);
		SQLINTEGER code=-1;
		RANLIFE_SQLLEN length=0;
		if (RanLifeSqlSuccess(status))
			status=::SQLGetData(statement,1,SQL_C_LONG,&code,sizeof(code),&length);
		if (!RanLifeSqlSuccess(status) || length!=RANLIFE_SQLLEN(sizeof(code)) ||
			(finish ? code!=1 : (code<0 || code>2))) return false;
		result=int(code);
		return true;
	}
}

bool COdbcManager::ClaimRanLifeStarterPotion(DWORD user, DWORD cha,
	DWORD fieldID, DWORD channel, const char* lease, int& result)
{
	result=-1;
	if (!m_pGameDB || !RanLifeStarterPotionArguments(user,cha,fieldID,channel,lease)) return false;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return false;
	const bool ok=RanLifeStarterPotionExecute(connection->hStmt,user,cha,fieldID,channel,lease,false,result);
	m_pGameDB->FreeConnection(connection);
	return ok;
}

bool COdbcManager::FinishRanLifeStarterPotion(DWORD user, DWORD cha,
	DWORD fieldID, DWORD channel, const char* lease, int& result)
{
	result=-1;
	if (!m_pGameDB || !RanLifeStarterPotionArguments(user,cha,fieldID,channel,lease)) return false;
	ODBC_STMT* connection=m_pGameDB->GetConnection();
	if (!connection) return false;
	const bool ok=RanLifeStarterPotionExecute(connection->hStmt,user,cha,fieldID,channel,lease,true,result);
	m_pGameDB->FreeConnection(connection);
	return ok;
}
