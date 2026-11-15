// One bounded RPC: the supplied native inventory image and receipt are
// committed together. Only the original 43 reviewed AI claims are accepted.
int COdbcManager::CommitRanLifePotionRecovery(DWORD user,DWORD cha,DWORD fieldID,
    DWORD channel,const char* lease,const BYTE* before,DWORD beforeSize,
    const BYTE* after,DWORD afterSize,DWORD missingMask,DWORD caseCode,BOOL consumedBox)
{
    if(!m_pGameDB || !RanLifeStarterPotionArguments(user,cha,fieldID,channel,lease) ||
        !before || !after || !beforeSize || !afterSize || beforeSize>2097152 || afterSize>2097152 ||
        !missingMask || missingMask>7 || caseCode<1 || caseCode>4 || (consumedBox!=TRUE && consumedBox!=FALSE))return -1;
    ODBC_STMT* connection=m_pGameDB->GetConnection();if(!connection)return -1;
    SQLHSTMT statement=connection->hStmt;
    char query[1024]={0};
    _snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; DECLARE @Result int,@Token uniqueidentifier; SET @Result=-1; "
        "SET @Token=CONVERT(uniqueidentifier,?); EXEC dbo.sp_RepairRanLifePotionInventory "
        "@UserNum=%u,@ChaNum=%u,@FieldServerID=%u,@Channel=%u,@LeaseToken=@Token,"
        "@Before=?,@After=?,@MissingMask=%u,@CaseCode=%u,@ConsumedBox=%u,@Result=@Result OUTPUT; SELECT @Result;",
        user,cha,fieldID,channel,missingMask,caseCode,consumedBox?1:0);
    SQLRETURN status=::SQLSetStmtAttr(statement,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)15,0);
    if(RanLifeSqlSuccess(status))status=::SQLPrepare(statement,(SQLCHAR*)query,SQL_NTS);
    RANLIFE_SQLLEN tokenLength=SQL_NTS,beforeLength=beforeSize,afterLength=afterSize;
    if(RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
        36,0,(SQLPOINTER)lease,37,&tokenLength);
    if(RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,2,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,
        beforeSize,0,(SQLPOINTER)before,beforeSize,&beforeLength);
    if(RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,3,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,
        afterSize,0,(SQLPOINTER)after,afterSize,&afterLength);
    if(RanLifeSqlSuccess(status))status=::SQLExecute(statement);
    if(RanLifeSqlSuccess(status))status=::SQLFetch(statement);
    SQLINTEGER result=-1;RANLIFE_SQLLEN length=0;
    if(RanLifeSqlSuccess(status))status=::SQLGetData(statement,1,SQL_C_LONG,&result,sizeof(result),&length);
    const bool ok=RanLifeSqlSuccess(status) && length==RANLIFE_SQLLEN(sizeof(result)) && result>=0 && result<=2;
    m_pGameDB->FreeConnection(connection);
    return ok?int(result):-1; // Unknown outcome is quarantined, never saved over.
}
