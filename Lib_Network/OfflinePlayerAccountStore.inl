// Include in exactly one COdbcManager implementation TU after its declaration.
// All session/receipt statements use the configured ACCOUNT/User DB only.
#include "OfflinePlayerAccountStore.h"

namespace OfflineAccountStoreDetail
{
    inline bool Execute(COdbcSupervisor* database,const char* statement,Parameter* parameters,unsigned int count)
    {
        typedef char StoreIntegerMustBeFourBytes[sizeof(SQLINTEGER)==4 && sizeof(int)==4 ? 1 : -1];
        typedef char StoreGuidMustBeSixteenBytes[sizeof(GUID)==16 ? 1 : -1];
        (void)sizeof(StoreIntegerMustBeFourBytes); (void)sizeof(StoreGuidMustBeSixteenBytes);
        if (!database || !statement || !parameters || !count || count>8) return false;
        ODBC_STMT* connection=database->GetConnection();
        if (!connection) return false;
        bool accepted=false;
        do
        {
            if (!connection->hStmt || ::SQLPrepareA(connection->hStmt,
                reinterpret_cast<SQLCHAR*>(const_cast<char*>(statement)),SQL_NTS)!=SQL_SUCCESS) break;
            bool bound=true;
            for (unsigned int index=0;index<count;++index)
            {
                Parameter& parameter=parameters[index];
                if (::SQLBindParameter(connection->hStmt,static_cast<SQLUSMALLINT>(index+1),
                    parameter.direction,parameter.valueType,parameter.parameterType,parameter.width,0,
                    parameter.data,parameter.size,parameter.length)!=SQL_SUCCESS)
                { bound=false;break; }
            }
            if (!bound || ::SQLExecute(connection->hStmt)!=SQL_SUCCESS) break;
            SQLRETURN result=SQL_SUCCESS;unsigned int drained=0;
            do {result=::SQLMoreResults(connection->hStmt);++drained;}
            while (result==SQL_SUCCESS && drained<64);
            if (result!=SQL_NO_DATA) break;
            accepted=true;
            for (unsigned int index=0;index<count;++index)
            {
                const Parameter& parameter=parameters[index];
                if (parameter.direction==SQL_PARAM_OUTPUT &&
                    (!parameter.length || *parameter.length!=parameter.size)) accepted=false;
            }
        } while (false);
        // Current supervisor physically destroys the connection. A future pool
        // must quarantine it if close/reset fails; never retain stack bindings.
        if (connection->hStmt)
        {
            if (::SQLFreeStmt(connection->hStmt,SQL_CLOSE)!=SQL_SUCCESS) accepted=false;
            if (::SQLFreeStmt(connection->hStmt,SQL_RESET_PARAMS)!=SQL_SUCCESS) accepted=false;
        }
        database->FreeConnection(connection);
        return accepted;
    }
    inline bool LoginText(const char* input,char (&output)[26],SQLLEN& length)
    {
        if (!input) return false;
        unsigned int last=0;while (last<=25 && input[last]) ++last;
        if (last>25) return false;
        unsigned int first=0;
        while (first<last && input[first]==' ') ++first;
        while (last>first && input[last-1]==' ') --last;
        if (first==last) return false;
        const unsigned int size=last-first;
        for (unsigned int i=0;i<size;++i) output[i]=input[first+i];
        output[size]=0;length=static_cast<SQLLEN>(size);return true;
    }
}

int COdbcManager::OfflineSessionStatus(DWORD user,GUID* tokenOut)
{
    using namespace OfflineAccountStoreDetail;
    if (tokenOut) {GUID empty={0};*tokenOut=empty;}
    if (!IntValue(user,true)) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),result=-1;
    GUID token={0};SQLLEN lengths[3]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Guid(token,lengths[1],true),Integer(result,lengths[2],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_OfflineSessionStatus(?,?,?)}",parameters,3) || result<0 || result>4 ||
        (result==0 ? OfflinePlayer::AccountStoreGuidValid(token) : !OfflinePlayer::AccountStoreGuidValid(token))) return -1;
    if (tokenOut && result>0)*tokenOut=token;
    return static_cast<int>(result);
}

int COdbcManager::OfflineSessionStatusByLogin(const char* id,DWORD& userOut)
{
    using namespace OfflineAccountStoreDetail;
    userOut=0;char login[26]={0};SQLLEN lengths[3]={0};
    if (!LoginText(id,login,lengths[0])) return -1;
    SQLINTEGER account=0,result=-1;
    Parameter name={SQL_PARAM_INPUT,SQL_C_CHAR,SQL_CHAR,25,login,sizeof(login),&lengths[0]};
    Parameter parameters[]={name,Integer(account,lengths[1],true),Integer(result,lengths[2],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_OfflineSessionStatusByLogin(?,?,?)}",parameters,3) || result<0 || result>4 ||
        (result==0 ? account!=0 : account<=0)) return -1;
    if (result>0)userOut=static_cast<DWORD>(account);
    return static_cast<int>(result);
}

int COdbcManager::OfflineSessionStatusToken(DWORD user,const GUID& token)
{
    using namespace OfflineAccountStoreDetail;
    if (!IntValue(user,true) || !OfflinePlayer::AccountStoreGuidValid(token)) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),result=-1;
    GUID owner=token;SQLLEN lengths[3]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Guid(owner,lengths[1]),Integer(result,lengths[2],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_OfflineSessionStatusToken(?,?,?)}",parameters,3) || result<0 || result>4) return -1;
    return static_cast<int>(result);
}

int COdbcManager::BeginOfflineSession(DWORD user,DWORD character,const GUID& token,DWORD mode,DWORD map,DWORD group,DWORD server)
{
    using namespace OfflineAccountStoreDetail;
    if (!IntValue(user,true) || !IntValue(character,true) || (mode!=1 && mode!=2) ||
        !IntValue(map,false) || !IntValue(group,false) || !IntValue(server,false) ||
        !OfflinePlayer::AccountStoreGuidValid(token)) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),characterID=static_cast<SQLINTEGER>(character),
        kind=static_cast<SQLINTEGER>(mode),mapID=static_cast<SQLINTEGER>(map),
        groupID=static_cast<SQLINTEGER>(group),serverID=static_cast<SQLINTEGER>(server),result=-1;
    GUID owner=token;SQLLEN lengths[8]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Integer(characterID,lengths[1]),Guid(owner,lengths[2]),
        Integer(kind,lengths[3]),Integer(mapID,lengths[4]),Integer(groupID,lengths[5]),Integer(serverID,lengths[6]),Integer(result,lengths[7],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_BeginOfflineSession(?,?,?,?,?,?,?,?)}",parameters,8) || (result!=0 && result!=1)) return -1;
    return static_cast<int>(result);
}

int COdbcManager::AdvanceOfflineSession(DWORD user,const GUID& token,int stage)
{
    using namespace OfflineAccountStoreDetail;
    if (!IntValue(user,true) || !OfflinePlayer::AccountStoreGuidValid(token) || stage<1 || stage>4) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),next=static_cast<SQLINTEGER>(stage),result=-1;
    GUID owner=token;SQLLEN lengths[4]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Guid(owner,lengths[1]),Integer(next,lengths[2]),Integer(result,lengths[3],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_AdvanceOfflineSession(?,?,?,?)}",parameters,4) || (result!=0 && result!=1)) return -1;
    return static_cast<int>(result);
}

int COdbcManager::FinishOfflineSession(DWORD user,const GUID& token,int gameTime,int totalTime,int offlineTime)
{
    using namespace OfflineAccountStoreDetail;
    if (!IntValue(user,true) || !OfflinePlayer::AccountStoreGuidValid(token) || gameTime<0 || totalTime<0 || offlineTime<0) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),game=static_cast<SQLINTEGER>(gameTime),
        total=static_cast<SQLINTEGER>(totalTime),offline=static_cast<SQLINTEGER>(offlineTime),result=-1;
    GUID owner=token;SQLLEN lengths[6]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Guid(owner,lengths[1]),Integer(game,lengths[2]),
        Integer(total,lengths[3]),Integer(offline,lengths[4]),Integer(result,lengths[5],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_FinishOfflineSession(?,?,?,?,?,?)}",parameters,6) || (result!=0 && result!=1)) return -1;
    return static_cast<int>(result);
}

int COdbcManager::DebitOfflineBotTime(DWORD user,DWORD seconds,DWORD freeLimit,const GUID& receipt)
{
    using namespace OfflineAccountStoreDetail;
    if (!IntValue(user,true) || !IntValue(seconds,false) || !IntValue(freeLimit,true) ||
        !OfflinePlayer::AccountStoreGuidValid(receipt)) return -1;
    SQLINTEGER account=static_cast<SQLINTEGER>(user),duration=static_cast<SQLINTEGER>(seconds),
        limit=static_cast<SQLINTEGER>(freeLimit),result=-1;
    GUID operation=receipt;SQLLEN lengths[5]={0};
    Parameter parameters[]={Integer(account,lengths[0]),Integer(duration,lengths[1]),Integer(limit,lengths[2]),
        Guid(operation,lengths[3]),Integer(result,lengths[4],true)};
    if (!Execute(m_pUserDB,"{call dbo.sp_OfflineBotDebit(?,?,?,?,?)}",parameters,5) || result< -2) return -1;
    return static_cast<int>(result);
}
