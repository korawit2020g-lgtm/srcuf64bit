// Included once by s_COdbcGameChaSave.cpp after the database scope header.
int COdbcManager::PaidRebirthTransactionAttempt(UFRebirth::Transaction& tx)
{
    using namespace UFRebirth;
    if (!ValidIdentity(tx.user,tx.character) || !ValidOperation(tx.operation) ||
        tx.mode>Status || tx.round>=Limit || !m_pUserDB || !m_pGameDB)
        return DatabaseError;

    // Bind the wallet to the actual native USER connection, including server.
    char userDatabase[129]={0},userServer[129]={0};
    ODBC_STMT* user=m_pUserDB->GetConnection();
    if (!user) return DatabaseError;
    bool walletKnown=SQL_SUCCEEDED(SQLExecDirect(user->hStmt,(SQLCHAR*)
        "SET NOCOUNT ON; SELECT DB_NAME(),CONVERT(varchar(128),SERVERPROPERTY('ServerName'));",SQL_NTS)) &&
        SQL_SUCCEEDED(SQLFetch(user->hStmt));
    SQLLEN length=0;
    if (walletKnown) walletKnown=SQL_SUCCEEDED(SQLGetData(user->hStmt,1,SQL_C_CHAR,userDatabase,sizeof(userDatabase),&length)) &&
        length>0 && length<sizeof(userDatabase);
    if (walletKnown) walletKnown=SQL_SUCCEEDED(SQLGetData(user->hStmt,2,SQL_C_CHAR,userServer,sizeof(userServer),&length)) &&
        length>0 && length<sizeof(userServer);
    m_pUserDB->FreeConnection(user);
    if (!walletKnown) return DatabaseError;

    DatabaseScope scope(m_pGameDB,tx.character);
    if (!scope.Valid()) return DatabaseError;
    ODBC_STMT* connection=scope.Connection();
    char operation[37]={0};
    _snprintf(operation,sizeof(operation),"%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
        tx.operation.Data1,tx.operation.Data2,tx.operation.Data3,tx.operation.Data4[0],tx.operation.Data4[1],
        tx.operation.Data4[2],tx.operation.Data4[3],tx.operation.Data4[4],tx.operation.Data4[5],tx.operation.Data4[6],tx.operation.Data4[7]);
    char query[1300]={0};
    _snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; EXEC dbo.sp_UFPaidRebirth @UserNum=%u,@ChaNum=%u,@Operation=?,"
        "@Mode=%u,@Round=%u,@Dex=%u,@Intel=%u,@Strong=%u,@Power=%u,@Spirit=%u,@Strength=%u,"
        "@StatsRemain=%u,@SkillPoint=%u,@StatsPerLevel=%u,@SkillsPerLevel=%u,@UserDatabase=?,@UserServer=?;",
        tx.user,tx.character,tx.mode,tx.round,tx.stats[0],tx.stats[1],tx.stats[2],tx.stats[3],tx.stats[4],tx.stats[5],
        tx.remaining,tx.skillPoints,tx.statsPerLevel,tx.skillsPerLevel);
    SQLLEN indicators[3]={SQL_NTS,SQL_NTS,SQL_NTS};
    char* texts[3]={operation,userDatabase,userServer};
    const SQLULEN capacities[3]={36,128,128};
    for (int i=0;i<3;++i)
        if (!SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,SQLUSMALLINT(i+1),SQL_PARAM_INPUT,
            SQL_C_CHAR,SQL_VARCHAR,capacities[i],0,texts[i],capacities[i]+1,&indicators[i]))) return DatabaseError;
    if (!SQL_SUCCEEDED(SQLExecDirect(connection->hStmt,(SQLCHAR*)query,SQL_NTS)) ||
        !SQL_SUCCEEDED(SQLFetch(connection->hStmt)))
        return tx.mode==Commit ? Indeterminate : DatabaseError;
    SQLBIGINT values[8]={0};
    for (int column=0;column<8;++column)
    {
        length=0;
        if (!SQL_SUCCEEDED(SQLGetData(connection->hStmt,column+1,SQL_C_SBIGINT,&values[column],sizeof(values[column]),&length)) ||
            length==SQL_NULL_DATA || values[column]<0)
            return tx.mode==Commit ? Indeterminate : DatabaseError;
    }
    if (values[0]>InvalidSettings || values[1]>Limit || values[2]>4294967295LL || values[3]>4294967295LL ||
        values[4]>2147483647LL || values[5]>2147483647LL || values[6]>65535 || values[7]>1)
        return tx.mode==Commit ? Indeterminate : DatabaseError;
    const DWORD expectedRound=tx.mode==Preview ? tx.round : tx.round+1;
    if (values[0]==Success && (values[1]!=expectedRound ||
        (tx.mode!=Preview && values[6]!=ResetLevel)))
        return tx.mode==Commit ? Indeterminate : DatabaseError;
    tx.reply.result=DWORD(values[0]);tx.reply.round=DWORD(values[1]);
    tx.reply.extraStats=DWORD(values[2]);tx.reply.extraSkills=DWORD(values[3]);
    tx.reply.points=values[4];tx.reply.onlinePoints=values[5];tx.reply.level=DWORD(values[6]);
    return int(values[0]);
}

int COdbcManager::PaidRebirthTransaction(UFRebirth::Transaction& transaction)
{
    const int result=PaidRebirthTransactionAttempt(transaction);
    if (result!=UFRebirth::Indeterminate || transaction.mode!=UFRebirth::Commit) return result;
    UFRebirth::Transaction recovery=transaction;
    recovery.mode=UFRebirth::Status;
    const int recovered=PaidRebirthTransactionAttempt(recovery);
    if (recovered==UFRebirth::Success)
    { transaction.reply=recovery.reply;return UFRebirth::Success; }
    if (recovered==UFRebirth::QuoteExpired) return UFRebirth::DatabaseError;
    return UFRebirth::Indeterminate;
}
