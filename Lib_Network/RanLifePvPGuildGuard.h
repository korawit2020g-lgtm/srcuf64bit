#ifndef RANLIFE_PVP_GUILD_GUARD_H
#define RANLIFE_PVP_GUILD_GUARD_H

#include <string>
#include <sstream>
#include <locale>

// Exact configured guild masters, not an assumed range of AI identities.
// The immutable snapshot is shared by party and hunt selection in a process.
namespace RanLifePvPGuildGuard
{
    enum { LEADER_COUNT=6 };
    struct Settings
    {
        bool valid;
        unsigned long leaders[LEADER_COUNT];
        Settings() : valid(false)
        { for (unsigned i=0;i<LEADER_COUNT;++i) leaders[i]=0; }
    };

    inline bool ParseUnsigned(const char* text,unsigned long& result)
    {
        if (!text || !*text) return false;
        unsigned long n=0;
        for (const char* p=text;*p;++p)
        {
            if (*p<'0' || *p>'9') return false;
            const unsigned digit=unsigned(*p-'0');
            if (n>20499UL/10UL || (n==20499UL/10UL && digit>20499UL%10UL)) return false;
            n=n*10UL+digit;
        }
        result=n;
        return true;
    }

    inline bool ValidLeaders(const unsigned long* leaders)
    {
        if (!leaders) return false;
        for (unsigned i=0;i<LEADER_COUNT;++i)
        {
            if (leaders[i]<20050UL || leaders[i]>20499UL) return false;
            for (unsigned j=0;j<i;++j)
                if (leaders[j]==leaders[i]) return false;
        }
        return true;
    }

    inline bool Same(const Settings& first,const Settings& second)
    {
        if (!first.valid || !second.valid) return false;
        for (unsigned i=0;i<LEADER_COUNT;++i)
            if (first.leaders[i]!=second.leaders[i]) return false;
        return true;
    }

    // DB rows are checked and protected inside the caller's SQL transaction.
    // Leader order is School1/2/3 first guild, then School1/2/3 second guild.
    inline bool BuildSql(const Settings& settings,std::string& result)
    {
        result.clear();
        if (!settings.valid || !ValidLeaders(settings.leaders)) return false;
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out << "DECLARE @PvPLeaders TABLE(Leader int NOT NULL PRIMARY KEY,School int NOT NULL); "
            << "INSERT @PvPLeaders(Leader,School) ";
        for (unsigned i=0;i<LEADER_COUNT;++i)
        {
            if (i) out << " UNION ALL ";
            out << "SELECT " << settings.leaders[i] << "," << i%3;
        }
        out << "; IF EXISTS(SELECT L.Leader FROM @PvPLeaders AS L "
            << "LEFT JOIN dbo.GuildInfo AS G WITH(UPDLOCK,HOLDLOCK) ON G.ChaNum=L.Leader "
            << "GROUP BY L.Leader HAVING COUNT(G.GuNum)<>1) "
            << "RAISERROR('RANLIFE_PVP_GUARD_GUILD_MISSING_OR_AMBIGUOUS',16,1); "
            << "IF EXISTS(SELECT 1 FROM @PvPLeaders AS L "
            << "INNER JOIN dbo.GuildInfo AS G WITH(UPDLOCK,HOLDLOCK) ON G.ChaNum=L.Leader "
            << "LEFT JOIN dbo.ChaInfo AS C WITH(UPDLOCK,HOLDLOCK) "
            << "ON C.ChaNum=L.Leader AND C.UserNum=L.Leader AND C.GuNum=G.GuNum "
            << "LEFT JOIN dbo.RanLifeAI AS A WITH(UPDLOCK,HOLDLOCK) "
            << "ON A.UserNum=L.Leader AND A.ChaNum=L.Leader "
            << "WHERE ISNULL(G.GuNum,0)<=0 OR ISNULL(G.GuExpire,-1)<>0 OR C.ChaNum IS NULL "
            << "OR ISNULL(C.ChaDeleted,-1)<>0 OR ISNULL(C.ChaSchool,-1)<>L.School OR A.UserNum IS NULL) "
            << "RAISERROR('RANLIFE_PVP_GUARD_LEADER_INVALID',16,1); "
            << "DECLARE @PvPReserved TABLE(UserNum int NOT NULL PRIMARY KEY); "
            << "INSERT @PvPReserved(UserNum) SELECT R.UserNum FROM dbo.RanLifeAI AS R WITH(UPDLOCK,HOLDLOCK) "
            << "INNER JOIN dbo.ChaInfo AS C WITH(UPDLOCK,HOLDLOCK) "
            << "ON C.UserNum=R.UserNum AND C.ChaNum=R.ChaNum "
            << "INNER JOIN dbo.GuildInfo AS G WITH(UPDLOCK,HOLDLOCK) ON G.GuNum=C.GuNum "
            << "INNER JOIN @PvPLeaders AS L ON L.Leader=G.ChaNum "
            << "WHERE R.UserNum BETWEEN 20050 AND 20499 AND R.UserNum=R.ChaNum; ";
        if (!out.good()) return false;
        result=out.str();
        return true;
    }

    bool ReadCurrent(Settings& settings);
    const Settings& Snapshot();
}
#endif
