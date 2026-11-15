#pragma once

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

// UserDB durable journal/receipt support only. This never starts a controller,
// authenticates a login, clears a timed lease, or proves a GameDB save committed.
// The server must fence authoritative owner + final-save acknowledgements.
namespace OfflinePlayer
{
    enum AccountSessionStage
    { ACCOUNT_RELEASED=0,ACCOUNT_PREPARING=1,ACCOUNT_ACTIVE=2,ACCOUNT_STOPPING=3,ACCOUNT_FINAL_SAVED=4 };
    inline bool AccountStoreGuidValid(const GUID& value)
    {
        const unsigned char* bytes=reinterpret_cast<const unsigned char*>(&value);
        unsigned char any=0;
        for (unsigned int i=0;i<sizeof(GUID);++i) any=static_cast<unsigned char>(any|bytes[i]);
        return any!=0;
    }
}

namespace OfflineAccountStoreDetail
{
    struct Parameter
    {
        SQLSMALLINT direction,valueType,parameterType;
        SQLULEN width;
        SQLPOINTER data;
        SQLLEN size;
        SQLLEN* length;
    };
    inline Parameter Integer(SQLINTEGER& value,SQLLEN& length,bool output=false)
    {
        length=output ? SQL_NULL_DATA : static_cast<SQLLEN>(sizeof(SQLINTEGER));
        Parameter result={static_cast<SQLSMALLINT>(output ? SQL_PARAM_OUTPUT : SQL_PARAM_INPUT),SQL_C_SLONG,
            SQL_INTEGER,10,&value,sizeof(value),&length};
        return result;
    }
    inline Parameter Guid(GUID& value,SQLLEN& length,bool output=false)
    {
        length=output ? SQL_NULL_DATA : static_cast<SQLLEN>(sizeof(GUID));
        Parameter result={static_cast<SQLSMALLINT>(output ? SQL_PARAM_OUTPUT : SQL_PARAM_INPUT),SQL_C_GUID,
            SQL_GUID,36,&value,sizeof(value),&length};
        return result;
    }
    inline bool IntValue(DWORD value,bool positive)
    { return value<=0x7fffffffUL && (!positive || value!=0); }
}
