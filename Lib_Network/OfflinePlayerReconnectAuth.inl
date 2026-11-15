#pragma once

// Included by exactly one COdbcManager implementation translation unit.
// This proof never changes account state or authorizes loading a character.
namespace
{
    bool CopyOfflineReconnectAuthText(const char* source, char* target,
        unsigned int maximum, bool trimSpaces, SQLLEN& length)
    {
        length=0;
        if (!source || !target) return false;
        unsigned int end=0;
        // Reject overlength data instead of relying on ODBC/SQL truncation.
        while (end<=maximum && source[end]) ++end;
        if (end>maximum) return false;
        unsigned int begin=0;
        if (trimSpaces)
        {
            while (begin<end && source[begin]==' ') ++begin;
            while (end>begin && source[end-1]==' ') --end;
        }
        const unsigned int count=end-begin;
        for (unsigned int index=0; index<count; ++index) target[index]=source[begin+index];
        target[count]=0;
        length=static_cast<SQLLEN>(count);
        return true;
    }

    void EraseOfflineReconnectAuthSecret(char* value, unsigned int size)
    {
        volatile char* target=value;
        while (size) { *target++=0; --size; }
    }
}

int COdbcManager::CheckOfflinePlayerReconnectAuth(const char* id, const char* pass,
    const char* ip, const char* proof, int index, int group, int server)
{
    typedef char OfflineReconnectIntegerMustBeFourBytes[
        sizeof(SQLINTEGER)==4 && sizeof(int)==4 ? 1 : -1];
    (void)sizeof(OfflineReconnectIntegerMustBeFourBytes);
    if (!m_pUserDB || index<0 || index>99 || group<0 || server<0) return DB_ERROR;

    char userID[26]={0}, password[26]={0}, address[26]={0};
    char dynamicProof[7]={0}, dynamicIndex[3]={0};
    SQLLEN idLength=0, passwordLength=0, addressLength=0, proofLength=0;
    const bool valid=CopyOfflineReconnectAuthText(id,userID,25,true,idLength) &&
        CopyOfflineReconnectAuthText(pass,password,25,true,passwordLength) &&
        CopyOfflineReconnectAuthText(ip,address,25,false,addressLength) &&
        CopyOfflineReconnectAuthText(proof,dynamicProof,6,true,proofLength) &&
        idLength>0 && passwordLength>0 && addressLength>0;
    if (!valid)
    {
        EraseOfflineReconnectAuthSecret(password,sizeof(password));
        EraseOfflineReconnectAuthSecret(dynamicProof,sizeof(dynamicProof));
        return DB_ERROR;
    }
    if (index>=10)
    {
        dynamicIndex[0]=static_cast<char>('0'+index/10);
        dynamicIndex[1]=static_cast<char>('0'+index%10);
    }
    else dynamicIndex[0]=static_cast<char>('0'+index);
    SQLLEN indexLength=index>=10 ? 2 : 1;
    SQLINTEGER groupValue=static_cast<SQLINTEGER>(group);
    SQLINTEGER serverValue=static_cast<SQLINTEGER>(server);
    SQLINTEGER authenticatedUser=-1;
    SQLLEN groupLength=sizeof(groupValue), serverLength=sizeof(serverValue);
    SQLLEN outputLength=SQL_NULL_DATA;
    int answer=DB_ERROR;
    ODBC_STMT* connection=m_pUserDB->GetConnection();
    if (connection)
    {
        struct Binding
        {
            SQLSMALLINT direction, valueType, parameterType;
            SQLULEN columnSize;
            SQLPOINTER value;
            SQLLEN bufferSize;
            SQLLEN* indicator;
        };
        Binding bindings[8]=
        {
            {SQL_PARAM_INPUT,SQL_C_CHAR,SQL_CHAR,25,userID,sizeof(userID),&idLength},
            {SQL_PARAM_INPUT,SQL_C_CHAR,SQL_CHAR,25,password,sizeof(password),&passwordLength},
            {SQL_PARAM_INPUT,SQL_C_CHAR,SQL_CHAR,25,address,sizeof(address),&addressLength},
            {SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,&groupValue,sizeof(groupValue),&groupLength},
            {SQL_PARAM_INPUT,SQL_C_SLONG,SQL_INTEGER,10,&serverValue,sizeof(serverValue),&serverLength},
            {SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,6,dynamicProof,sizeof(dynamicProof),&proofLength},
            {SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,2,dynamicIndex,sizeof(dynamicIndex),&indexLength},
            {SQL_PARAM_OUTPUT,SQL_C_SLONG,SQL_INTEGER,10,&authenticatedUser,sizeof(authenticatedUser),&outputLength}
        };
        do
        {
            if (!connection->hStmt) break;
            SQLCHAR statement[]="{call dbo.sp_OfflinePlayerReconnectAuth(?,?,?,?,?,?,?,?)}";
            // No formatted SQL, diagnostics, or parameter logging on any path.
            if (::SQLPrepareA(connection->hStmt,statement,SQL_NTS)!=SQL_SUCCESS) break;
            bool bound=true;
            for (SQLUSMALLINT at=0; at<8; ++at)
            {
                Binding& binding=bindings[at];
                if (::SQLBindParameter(connection->hStmt,static_cast<SQLUSMALLINT>(at+1),
                    binding.direction,binding.valueType,binding.parameterType,
                    binding.columnSize,0,binding.value,binding.bufferSize,
                    binding.indicator)!=SQL_SUCCESS)
                { bound=false; break; }
            }
            if (!bound || ::SQLExecute(connection->hStmt)!=SQL_SUCCESS) break;
            SQLRETURN result=SQL_SUCCESS;
            unsigned int results=0;
            do
            {
                result=::SQLMoreResults(connection->hStmt);
                ++results;
            } while (result==SQL_SUCCESS && results<64);
            // OUTPUT parameters are not valid until all results are drained.
            // Warning, async, data-at-execution, excessive results, and every
            // unrecognized status fail closed; none are treated as a denial.
            if (result!=SQL_NO_DATA || outputLength!=sizeof(authenticatedUser) ||
                authenticatedUser<0) break;
            answer=static_cast<int>(authenticatedUser); // Zero is explicit denial.
        } while (false);

        // All stack-backed bindings are detached before returning the handle.
        // The current supervisor destroys this connection on FreeConnection.
        // A future pool must quarantine handles if either cleanup call fails.
        if (connection->hStmt)
        {
            if (::SQLFreeStmt(connection->hStmt,SQL_CLOSE)!=SQL_SUCCESS) answer=DB_ERROR;
            if (::SQLFreeStmt(connection->hStmt,SQL_RESET_PARAMS)!=SQL_SUCCESS) answer=DB_ERROR;
        }
        m_pUserDB->FreeConnection(connection);
    }
    EraseOfflineReconnectAuthSecret(password,sizeof(password));
    EraseOfflineReconnectAuthSecret(dynamicProof,sizeof(dynamicProof));
    return answer;
}
