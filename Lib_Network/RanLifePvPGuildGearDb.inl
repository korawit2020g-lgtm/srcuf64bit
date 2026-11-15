// The same RPC checks eligibility without images and commits with both images.
int COdbcManager::RanLifePvPGuildGear(DWORD user,DWORD cha,DWORD fieldID,DWORD channel,const char* lease,
    DWORD leader,DWORD guild,DWORD school,const BYTE* before,DWORD beforeSize,const BYTE* after,DWORD afterSize)
{
    const bool writing=before!=NULL;
    if(!m_pGameDB || !RanLifeStarterPotionArguments(user,cha,fieldID,channel,lease) ||
        leader<20050 || leader>20499 || !guild || guild>0x7fffffffUL || school>=3 ||
        writing!=(after!=NULL) || writing!=(beforeSize!=0) || writing!=(afterSize!=0) ||
        beforeSize>2097152 || afterSize>2097152) return -1;

    ODBC_STMT* connection=m_pGameDB->GetConnection();
    if(!connection)return -1;
    SQLHSTMT statement=connection->hStmt;
    char query[1024]={0};
    _snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; DECLARE @Result int,@Token uniqueidentifier; SET @Result=-2; "
        "SET @Token=CONVERT(uniqueidentifier,?); "
        "IF OBJECT_ID(N'dbo.sp_RanLifePvPGuildGear',N'P') IS NOT NULL "
        "EXEC dbo.sp_RanLifePvPGuildGear @UserNum=%u,@ChaNum=%u,@FieldServerID=%u,"
        "@Channel=%u,@LeaseToken=@Token,@Leader=%u,@Guild=%u,@School=%u%s,@Result=@Result OUTPUT; SELECT @Result;",
        user,cha,fieldID,channel,leader,guild,school,writing?",@Before=?,@After=?":"");
    SQLRETURN status=::SQLSetStmtAttr(statement,SQL_ATTR_QUERY_TIMEOUT,(SQLPOINTER)15,0);
    if(RanLifeSqlSuccess(status))status=::SQLPrepare(statement,(SQLCHAR*)query,SQL_NTS);
    RANLIFE_SQLLEN tokenLength=SQL_NTS,beforeLength=beforeSize,afterLength=afterSize;
    if(RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
        36,0,(SQLPOINTER)lease,37,&tokenLength);
    if(writing && RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,2,SQL_PARAM_INPUT,SQL_C_BINARY,
        SQL_LONGVARBINARY,beforeSize,0,(SQLPOINTER)before,beforeSize,&beforeLength);
    if(writing && RanLifeSqlSuccess(status))status=::SQLBindParameter(statement,3,SQL_PARAM_INPUT,SQL_C_BINARY,
        SQL_LONGVARBINARY,afterSize,0,(SQLPOINTER)after,afterSize,&afterLength);
    if(RanLifeSqlSuccess(status))status=::SQLExecute(statement);
    if(RanLifeSqlSuccess(status))status=::SQLFetch(statement);
    SQLINTEGER result=-1;RANLIFE_SQLLEN length=0;
    if(RanLifeSqlSuccess(status))status=::SQLGetData(statement,1,SQL_C_LONG,&result,sizeof(result),&length);
    const bool ok=RanLifeSqlSuccess(status) && length==RANLIFE_SQLLEN(sizeof(result)) && result>=-2 && result<=3;
    m_pGameDB->FreeConnection(connection);
    return ok?int(result):-1;
}
