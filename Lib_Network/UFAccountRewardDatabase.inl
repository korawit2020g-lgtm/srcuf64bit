// Included once by s_COdbcGameChaSave.cpp, after manager and scope headers.
namespace UFAccountReward
{
    inline bool ValidInventoryImage(const BYTE* image,DWORD bytes)
    {
        if (!image || bytes<3*sizeof(DWORD) || bytes>MaxInventoryBytes) return false;
        DWORD header[3]={0};std::memcpy(header,image,sizeof(header));
        const DWORD cells=DWORD(EM_INVENSIZE_X)*DWORD(EM_INVEN_TOTAL_SIZE_Y);
        return header[0]==SINVENITEM_SAVE::VERSION && header[1]==sizeof(SINVENITEM_SAVE) &&
            header[2]<=cells && bytes==sizeof(header)+header[2]*sizeof(SINVENITEM_SAVE);
    }
    struct BlobParameter
    {
        const BYTE* data;
        DWORD size;
        bool sent;
        BlobParameter() : data(NULL),size(0),sent(false) {}
    };
    struct DataExecutionGuard
    {
        SQLHSTMT statement;
        bool pending;
        explicit DataExecutionGuard(SQLHSTMT value) : statement(value),pending(false) {}
        ~DataExecutionGuard() { if (pending) SQLCancel(statement); }
    };
}

int COdbcManager::AccountRewardTransactionAttempt(UFAccountReward::Transaction& tx)
{
    using namespace UFAccountReward;
    if (!ValidIdentity(tx.user,tx.character) || !ValidOperation(tx.operation) ||
        (tx.reward!=195 && tx.reward!=260) || tx.mode>Status || !m_pGameDB)
        return InvalidRequest;
    if (tx.mode==Commit && (tx.generation>=2147483647U || !ValidClass(tx.classMask) ||
        !ValidInventoryImage(tx.before,tx.beforeSize) || !ValidInventoryImage(tx.after,tx.afterSize)))
        return InvalidRequest;

    UFRebirth::DatabaseScope scope(m_pGameDB,tx.character);
    if (!scope.Valid()) return DatabaseError;
    ODBC_STMT* connection=scope.Connection();
    char operation[37]={0};
    _snprintf(operation,sizeof(operation),"%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
        tx.operation.Data1,tx.operation.Data2,tx.operation.Data3,tx.operation.Data4[0],tx.operation.Data4[1],
        tx.operation.Data4[2],tx.operation.Data4[3],tx.operation.Data4[4],tx.operation.Data4[5],tx.operation.Data4[6],tx.operation.Data4[7]);
    char query[500]={0};
    _snprintf(query,sizeof(query)-1,
        "SET NOCOUNT ON; EXEC dbo.sp_UFAccountReward @UserNum=%u,@ChaNum=%u,@RewardKey=%u,"
        "@Operation=?,@Mode=%u,@Generation=%u,@Class=%u,@Before=?,@After=?;",
        tx.user,tx.character,tx.reward,tx.mode,tx.mode==Commit?tx.generation:0,tx.mode==Commit?tx.classMask:0);
    if (!SQL_SUCCEEDED(SQLPrepare(connection->hStmt,(SQLCHAR*)query,SQL_NTS))) return DatabaseError;
    SQLLEN operationLength=SQL_NTS;
    if (!SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,1,SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
        36,0,operation,sizeof(operation),&operationLength))) return DatabaseError;
    BlobParameter blobs[2];
    blobs[0].data=tx.before;blobs[0].size=tx.beforeSize;
    blobs[1].data=tx.after;blobs[1].size=tx.afterSize;
    SQLLEN indicators[2]={SQL_NULL_DATA,SQL_NULL_DATA};
    for (int i=0;i<2;++i)
    {
        if (tx.mode==Commit) indicators[i]=SQL_LEN_DATA_AT_EXEC(SQLLEN(blobs[i].size));
        if (!SQL_SUCCEEDED(SQLBindParameter(connection->hStmt,SQLUSMALLINT(i+2),SQL_PARAM_INPUT,
            SQL_C_BINARY,SQL_LONGVARBINARY,tx.mode==Commit?blobs[i].size:1,0,&blobs[i],0,&indicators[i])))
            return DatabaseError;
    }
    // Once execution is attempted, a communication error cannot prove rollback.
    const int unknown=tx.mode==Commit ? Indeterminate : DatabaseError;
    DataExecutionGuard execution(connection->hStmt);
    SQLRETURN result=SQLExecute(connection->hStmt);
    execution.pending=result==SQL_NEED_DATA;
    while (result==SQL_NEED_DATA)
    {
        SQLPOINTER token=NULL;result=SQLParamData(connection->hStmt,&token);
        if (result!=SQL_NEED_DATA) break;
        BlobParameter* blob=NULL;
        if (token==&blobs[0]) blob=&blobs[0];
        else if (token==&blobs[1]) blob=&blobs[1];
        if (!blob || blob->sent || tx.mode!=Commit) return unknown;
        for (DWORD offset=0;offset<blob->size;)
        {
            const DWORD remaining=blob->size-offset;
            const DWORD chunk=remaining>65536U?65536U:remaining;
            if (!SQL_SUCCEEDED(SQLPutData(connection->hStmt,(SQLPOINTER)(blob->data+offset),SQLLEN(chunk))))
                return unknown;
            offset+=chunk;
        }
        blob->sent=true;
    }
    if (SQL_SUCCEEDED(result)) execution.pending=false;
    if (!SQL_SUCCEEDED(result) || (tx.mode==Commit && (!blobs[0].sent || !blobs[1].sent))) return unknown;
    SQLSMALLINT columns=0;
    if (!SQL_SUCCEEDED(SQLNumResultCols(connection->hStmt,&columns)) || columns!=2 ||
        !SQL_SUCCEEDED(SQLFetch(connection->hStmt))) return unknown;
    SQLBIGINT values[2]={-1,-1};
    for (int column=0;column<2;++column)
    {
        SQLLEN length=0;
        if (!SQL_SUCCEEDED(SQLGetData(connection->hStmt,SQLUSMALLINT(column+1),SQL_C_SBIGINT,
            &values[column],sizeof(values[column]),&length)) || length==SQL_NULL_DATA || values[column]<0)
            return unknown;
    }
    if (values[0]>NotFound || values[1]>2147483647LL ||
        (values[0]==Success && (values[1]==0 || (tx.mode==Commit && values[1]!=SQLBIGINT(tx.generation)+1))))
        return unknown;
    if (SQLFetch(connection->hStmt)!=SQL_NO_DATA || SQLMoreResults(connection->hStmt)!=SQL_NO_DATA) return unknown;
    tx.resultGeneration=DWORD(values[1]);return int(values[0]);
}

int COdbcManager::AccountRewardTransaction(UFAccountReward::Transaction& transaction)
{
    const int result=AccountRewardTransactionAttempt(transaction);
    if (result!=UFAccountReward::Indeterminate || transaction.mode!=UFAccountReward::Commit) return result;
    UFAccountReward::Transaction recovery=transaction;recovery.mode=UFAccountReward::Status;
    const int recovered=AccountRewardTransactionAttempt(recovery);
    if (recovered==UFAccountReward::Success && recovery.resultGeneration==transaction.generation+1)
    { transaction.resultGeneration=recovery.resultGeneration;return UFAccountReward::Success; }
    // Missing/failed status is not permission to create another operation.
    return UFAccountReward::Indeterminate;
}
