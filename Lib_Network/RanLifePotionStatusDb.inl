// Include after RanLifeStarterPotionDb.inl. This operation never creates a
// receipt: a full inventory must still be able to discover an old pending kit.
bool COdbcManager::QueryRanLifeStarterPotionState(DWORD user,DWORD cha,
    DWORD fieldID,DWORD channel,const char* lease,int& result)
{
    result=-1;
    if(!m_pGameDB || !RanLifeStarterPotionArguments(user,cha,fieldID,channel,lease))return false;
    ODBC_STMT* connection=m_pGameDB->GetConnection();if(!connection)return false;
    SQLHSTMT statement=connection->hStmt;
    char query[2048]={0};
    const int written=_snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.RanLifeAI AS R "
        "WHERE R.UserNum=%u AND R.ChaNum=%u AND R.Enabled=1 AND R.LifecycleState=2 "
        "AND R.DesiredMode=1 AND R.DesiredActive=1 AND R.DesiredRevision>0 "
        "AND R.DesiredFieldServerID=%u AND R.DesiredChannel=%u "
        "AND R.LeaseFieldServerID=%u AND R.LeaseToken=CONVERT(uniqueidentifier,?) "
        "AND R.LeaseUntil>=GETDATE() AND EXISTS(SELECT 1 FROM dbo.ChaInfo AS C "
        "WHERE C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum AND C.ChaDeleted=0)) "
        "THEN CASE WHEN NOT EXISTS(SELECT 1 FROM dbo.RanLifeStarterPotionGrant WHERE UserNum=%u) THEN 3 "
        "WHEN (SELECT COUNT(*) FROM dbo.RanLifeStarterPotionGrant WHERE UserNum=%u)<>1 THEN -1 "
        "WHEN EXISTS(SELECT 1 FROM dbo.RanLifeStarterPotionGrant WHERE UserNum=%u AND ChaNum=%u AND KitVersion=1 AND State=2) THEN 0 "
        "WHEN EXISTS(SELECT 1 FROM dbo.RanLifeStarterPotionGrant WHERE UserNum=%u AND ChaNum=%u AND KitVersion=1 AND State=1) THEN 2 "
        "ELSE -1 END ELSE -1 END;",
        user,cha,fieldID,channel,fieldID,user,user,user,cha,user,cha);
    SQLRETURN status=SQL_ERROR;
    if(written>0 && written<int(sizeof(query)-1))
        status=::SQLSetStmtAttr(statement,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)15,0);
    if(RanLifeSqlSuccess(status))status=::SQLPrepare(statement,(SQLCHAR*)query,SQL_NTS);
    RANLIFE_SQLLEN tokenLength=SQL_NTS;
    if(RanLifeSqlSuccess(status))
        status=::SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
            RANLIFE_LEASE_TOKEN_LENGTH-1,0,(SQLPOINTER)lease,RANLIFE_LEASE_TOKEN_LENGTH,&tokenLength);
    if(RanLifeSqlSuccess(status))status=::SQLExecute(statement);
    if(RanLifeSqlSuccess(status))status=::SQLFetch(statement);
    SQLINTEGER code=-1;RANLIFE_SQLLEN length=0;
    if(RanLifeSqlSuccess(status))status=::SQLGetData(statement,1,SQL_C_LONG,&code,sizeof(code),&length);
    const bool ok=RanLifeSqlSuccess(status) && length==RANLIFE_SQLLEN(sizeof(code)) &&
        (code==0 || code==2 || code==3);
    m_pGameDB->FreeConnection(connection);
    if(ok)result=int(code);
    return ok;
}
