#pragma once

// Included after RanLifeBuildAutoProfile. Export only: no ODBC, account lookup,
// player template, live actor, identity reseed, or game-database mutation.
#include <sstream>
#include <iomanip>
#include <locale>
#include <limits.h>
#include <float.h>

namespace RanLifeFreshSqlDetail
{
    enum { MAX_BLOB_BYTES=1024*1024, MAX_PROFILE_BYTES=4*1024*1024 };
    const ULONGLONG MAX_FILE_BYTES=256ULL*1024ULL*1024ULL;

    class Output
    {
        HANDLE handle;
        std::string temporary;
        ULONGLONG total;
        bool ownTemporary;
    public:
        Output():handle(INVALID_HANDLE_VALUE),total(0),ownTemporary(false){}
        ~Output()
        {
            if(handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);
            if(ownTemporary)DeleteFileA(temporary.c_str());
        }
        bool Open(const char* path)
        {
            if(!path || !*path || strlen(path)>MAX_PATH-16 ||
                GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)return false;
            temporary=path;temporary+=".partial";
            handle=CreateFileA(temporary.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,
                FILE_ATTRIBUTE_NORMAL,NULL);
            ownTemporary=handle!=INVALID_HANDLE_VALUE;
            return ownTemporary;
        }
        bool Write(const std::string& value)
        {
            if(handle==INVALID_HANDLE_VALUE || value.size()>MAX_FILE_BYTES ||
                total+value.size()>MAX_FILE_BYTES)return false;
            size_t offset=0;
            while(offset<value.size())
            {
                const DWORD remaining=DWORD(value.size()-offset);
                DWORD written=0;
                if(!WriteFile(handle,value.data()+offset,remaining,&written,NULL) || !written)return false;
                offset+=written;
            }
            total+=value.size();return true;
        }
        bool Publish(const char* path)
        {
            if(handle==INVALID_HANDLE_VALUE || !FlushFileBuffers(handle))return false;
            HANDLE completed=handle;handle=INVALID_HANDLE_VALUE;
            if(!CloseHandle(completed))return false;
            // No MOVEFILE_REPLACE_EXISTING: a race or existing export fails.
            if(!MoveFileExA(temporary.c_str(),path,MOVEFILE_WRITE_THROUGH))return false;
            ownTemporary=false;return true;
        }
    private:
        Output(const Output&);
        Output& operator=(const Output&);
    };

    inline std::string Hex(const BYTE* bytes,DWORD count)
    {
        static const char digits[]="0123456789ABCDEF";
        std::string value;value.reserve(size_t(count)*2);
        for(DWORD i=0;i<count;++i)
        {value+=digits[bytes[i]>>4];value+=digits[bytes[i]&15];}
        return value;
    }

    typedef BOOL (SCHARDATA2::*Serializer)(CByteStream&) const;
    inline bool Blob(Output& output,const SCHARDATA2& profile,Serializer serializer,DWORD& profileBytes)
    {
        CByteStream stream;
        if(!(profile.*serializer)(stream))return false;
        LPBYTE bytes=NULL;DWORD count=0;stream.GetBuffer(bytes,count);
        if(!bytes || !count || count>MAX_BLOB_BYTES ||
            profileBytes>MAX_PROFILE_BYTES-count)return false;
        profileBytes+=count;
        if(!output.Write("("))return false;
        for(DWORD offset=0;offset<count;)
        {
            // Each literal stays below 8000 binary bytes. MAX is applied to
            // every operand, so concatenation cannot truncate at 8000 bytes.
            const DWORD chunk=(count-offset)>4000?4000:count-offset;
            if(offset && !output.Write("+"))return false;
            if(!output.Write("CONVERT(varbinary(max),0x"+Hex(bytes+offset,chunk)+")"))return false;
            offset+=chunk;
        }
        return output.Write(")");
    }

    inline bool Valid(SCHARDATA2& profile,DWORD user)
    {
        const DWORD ordinal=user-RANLIFE_VIRTUAL_USER_BASE;
        const WORD school=WORD(ordinal%GLSCHOOL_NUM);
        const EMCHARINDEX job=g_RanLifeAutoProfiles[(ordinal/GLSCHOOL_NUM)%RANLIFE_AUTO_PROFILE_COUNT];
        if(profile.GetUserID()!=user || profile.m_dwServerID!=0 || profile.m_wLevel!=1 ||
            profile.m_wSchool!=school || profile.GETCHARINDEX()!=job ||
            profile.m_wSex!=CharIndexToGender(job) || profile.m_sExperience.lnNow!=0 ||
            profile.m_lnMoney<0 || profile.m_lnReExp<0 ||
            !profile.m_sHP.wNow || profile.m_sHP.wNow!=profile.m_sHP.wMax ||
            !profile.m_sMP.wNow || profile.m_sMP.wNow!=profile.m_sMP.wMax ||
            !profile.m_sSP.wNow || profile.m_sSP.wNow!=profile.m_sSP.wMax ||
            !_finite(profile.m_vStartPos.x) || !_finite(profile.m_vStartPos.y) ||
            !_finite(profile.m_vStartPos.z) || !_finite(profile.m_fScaleRange) ||
            profile.m_fScaleRange<=0.0f)return false;
        // Defaults and actual school start constants must agree; do not invent
        // coordinates or borrow another school's template to complete a batch.
        static const DWORD schoolMaps[GLSCHOOL_NUM]={2,5,8};
        if(GLCONST_CHAR::nidSTARTMAP[school].dwID!=schoolMaps[school] ||
            profile.m_sStartMapID.dwID!=GLCONST_CHAR::nidSTARTMAP[school].dwID ||
            profile.m_dwStartGate!=GLCONST_CHAR::dwSTARTGATE[school])return false;
        size_t badgeLength=0;
        while(badgeLength<sizeof(profile.m_szBadge) && profile.m_szBadge[badgeLength])++badgeLength;
        return badgeLength<sizeof(profile.m_szBadge) && badgeLength<=51;
    }

    inline bool Row(Output& output,const SCHARDATA2& p,DWORD user)
    {
        std::ostringstream sql;sql.imbue(std::locale::classic());
        sql<<std::setprecision(9);
        sql<<"INSERT #RLRepairFresh VALUES ("<<user<<','<<p.m_dwServerID<<','
            <<int(p.m_emTribe)<<','<<int(p.m_emClass)<<','<<p.m_wSchool<<','
            <<p.m_wHair<<','<<p.m_wFace<<','<<p.m_nLiving<<','<<p.m_nBright<<','
            <<p.m_wLevel<<','<<p.m_lnMoney<<','<<p.m_sStats.wDex<<','<<p.m_sStats.wInt<<','
            <<p.m_sStats.wStr<<','<<p.m_sStats.wPow<<','<<p.m_sStats.wSpi<<','<<p.m_sStats.wSta<<','
            <<p.m_wStatsPoint<<','<<p.m_wAP<<','<<p.m_wDP<<','<<p.m_wPA<<','<<p.m_wSA<<','
            <<p.m_sExperience.lnNow<<','<<p.m_dwSkillPoint<<','
            <<LONG(p.m_sHP.dwData)<<','<<LONG(p.m_sMP.dwData)<<','<<LONG(p.m_sSP.dwData)<<','
            <<p.m_wPK<<','<<LONG(p.m_sStartMapID.dwID)<<','<<LONG(p.m_dwStartGate)<<','
            <<p.m_vStartPos.x<<','<<p.m_vStartPos.y<<','<<p.m_vStartPos.z<<','
            <<p.m_wHairColor<<','<<p.m_wSex<<','<<p.m_lnReExp<<','<<p.m_fScaleRange<<','
            <<p.m_sCombatPoint.wNow<<",CONVERT(varchar(51),0x"
            <<Hex(reinterpret_cast<const BYTE*>(p.m_szBadge),DWORD(strlen(p.m_szBadge)))<<"),"
            <<(p.m_bEnableEquipmentLock?1:0)<<','<<(p.m_bEquipmentLockStatus?1:0)<<','
            <<p.m_wColorName<<','<<p.m_wFeedStyle<<',';
        if(!sql.good() || !output.Write(sql.str()))return false;
        static const Serializer serializers[]={
            &SCHARDATA2::GETEXPSKILLS_BYBUF,&SCHARDATA2::GETSKILL_QUICKSLOT,
            &SCHARDATA2::GETACTION_QUICKSLOT,&SCHARDATA2::GETPUTONITEMS_BYBUF,
            &SCHARDATA2::GETINVENTORYE_BYBUF,&SCHARDATA2::GETQUESTPLAY,
            &SCHARDATA2::GETITEMFOOD_BYBUF,&SCHARDATA2::GETACTIVITY_BYBUF,&SCHARDATA2::GETCODEX_BYBUF};
        DWORD profileBytes=0;
        for(unsigned i=0;i<sizeof(serializers)/sizeof(serializers[0]);++i)
        {
            if(i && !output.Write(","))return false;
            if(!Blob(output,p,serializers[i],profileBytes))return false;
        }
        return output.Write(");\r\n");
    }
}

bool RanLifeExportFreshProfilesSql(const char* path)
{
    using namespace RanLifeFreshSqlDetail;
    try
    {
        if(CCfg::GetInstance()->GetServerGroup()!=0)return false;
        // Requiring every intended profile prevents the normal auto-profile
        // fallback from silently substituting another profession or school.
        for(WORD school=0;school<GLSCHOOL_NUM;++school)
            for(int job=0;job<RANLIFE_AUTO_PROFILE_COUNT;++job)
                if(!GLCONST_CHAR::VAID_CHAR_DATA2(school,g_RanLifeAutoProfiles[job]))return false;
        Output output;if(!output.Open(path))return false;
        if(!output.Write(
            "/* Canonical fresh level-1 AI profiles only. No registry names or player data. */\r\n"
            "SET NOCOUNT ON;\r\n"
            "IF DB_NAME()<>N'RanGame1' BEGIN RAISERROR('Select RanGame1 before staging fresh AI profiles.',16,1); RETURN; END;\r\n"
            "IF OBJECT_ID(N'tempdb..#RLRepairFresh') IS NOT NULL BEGIN RAISERROR('Fresh staging already exists; use a new query connection.',16,1); RETURN; END;\r\n"
            "CREATE TABLE #RLRepairFresh (\r\n"
            "UserNum int NOT NULL PRIMARY KEY,SGNum int NOT NULL,ChaTribe int NOT NULL,ChaClass int NOT NULL,\r\n"
            "ChaSchool int NOT NULL,ChaHair int NOT NULL,ChaFace int NOT NULL,ChaLiving int NOT NULL,ChaBright int NOT NULL,\r\n"
            "ChaLevel int NOT NULL,ChaMoney bigint NOT NULL,ChaDex int NOT NULL,ChaIntel int NOT NULL,ChaStrong int NOT NULL,\r\n"
            "ChaPower int NOT NULL,ChaSpirit int NOT NULL,ChaStrength int NOT NULL,ChaStRemain int NOT NULL,\r\n"
            "ChaAttackP int NOT NULL,ChaDefenseP int NOT NULL,ChaFightA int NOT NULL,ChaShootA int NOT NULL,ChaExp bigint NOT NULL,\r\n"
            "ChaSkillPoint int NOT NULL,ChaHP int NOT NULL,ChaMP int NOT NULL,ChaSP int NOT NULL,ChaPK int NOT NULL,\r\n"
            "ChaStartMap int NOT NULL,ChaStartGate int NOT NULL,ChaPosX float NOT NULL,ChaPosY float NOT NULL,ChaPosZ float NOT NULL,\r\n"
            "ChaHairColor int NOT NULL,ChaSex int NOT NULL,ChaReExp bigint NOT NULL,ChaScaleRange float NOT NULL,ChaCP int NOT NULL,\r\n"
            "ChaBadge varchar(51) COLLATE DATABASE_DEFAULT NOT NULL,ChaEquipmentLockEnable int NOT NULL,ChaEquipmentLockStatus int NOT NULL,\r\n"
            "ChaColorName int NOT NULL,ChaFeedStyle int NOT NULL,\r\n"
            "ChaSkills varbinary(max) NOT NULL,ChaSkillSlot varbinary(max) NOT NULL,ChaActionSlot varbinary(max) NOT NULL,\r\n"
            "ChaPutOnItems varbinary(max) NOT NULL,ChaInven varbinary(max) NOT NULL,ChaQuest varbinary(max) NOT NULL,\r\n"
            "ChaItemFood varbinary(max) NOT NULL,ChaActivity varbinary(max) NOT NULL,ChaCodex varbinary(max) NOT NULL);\r\n"))return false;
        for(DWORD user=RANLIFE_VIRTUAL_USER_BASE;user<=RANLIFE_VIRTUAL_USER_LIMIT;++user)
        {
            char name[32]={0};_snprintf(name,sizeof(name)-1,"RL%u",user);
            SCHARDATA2 profile;
            if(!RanLifeBuildAutoProfile(user,name,profile) || !Valid(profile,user) ||
                !Row(output,profile,user))return false;
        }
        if(!output.Write(
            "IF (SELECT COUNT(*) FROM #RLRepairFresh)<>500 BEGIN RAISERROR('Fresh profile count is not 500.',16,1); RETURN; END;\r\n"
            "SELECT N'FRESH_PROFILES_STAGED_ONLY_NO_GAME_DATA_CHANGED' AS FreshProfileResult,COUNT(*) AS FreshProfileCount FROM #RLRepairFresh;\r\n"))return false;
        return output.Publish(path);
    }
    catch(...){return false;}
}
