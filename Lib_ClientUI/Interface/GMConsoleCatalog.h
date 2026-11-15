#pragma once

// Presentation of the existing dxincommand routes. The native parser and
// server still own execution and permissions.
namespace GMConsoleCatalog
{
    struct Entry { const char* label; const char* syntax; int minimumRank; };
    struct Category { const char* label; const Entry* entries; int count; };
    enum { CATEGORY_COUNT = 8, MAX_ENTRIES = 16 };
    static const char Catalog[] = "\xA4\xC5\xD1\xA7\xA4\xD3\xCA\xD1\xE8\xA7";
    static const char Quick[] = "\xA4\xD3\xCA\xD1\xE8\xA7\xB4\xE8\xC7\xB9";
    static const char Activity[] = "AI \xA1\xD4\xA8\xA1\xC3\xC3\xC1";
    static const char CatalogHint[] = "\xE0\xC5\xD7\xCD\xA1\xCB\xC1\xC7\xB4\xE1\xC5\xE9\xC7\xA1\xB4\xA4\xD3\xCA\xD1\xE8\xA7\xE0\xBE\xD7\xE8\xCD\xE3\xCA\xE8\xE3\xB9\xAA\xE8\xCD\xA7\xBE\xD4\xC1\xBE\xEC \xE1\xA1\xE9\xA4\xE8\xD2\xB7\xD5\xE8\xCD\xC2\xD9\xE8\xE3\xB9 < > \xA1\xE8\xCD\xB9\xA1\xB4\xC3\xD1\xB9";
    static const char FillTemplate[] = "\xA1\xC3\xCD\xA1\xA4\xE8\xD2\xA8\xC3\xD4\xA7\xE1\xB7\xB9\xA2\xE9\xCD\xA4\xC7\xD2\xC1\xE3\xB9 < > \xA1\xE8\xCD\xB9\xA1\xB4\xC3\xD1\xB9";
    static const char ActivityHint[] = "\xA1\xD3\xCB\xB9\xB4\xA4\xE8\xD2 AI \xE1\xC2\xA1\xB5\xD2\xC1\xCA\xB6\xD2\xBA\xD1\xB9\xE1\xC5\xD0\xE1\xC1\xBE \xE1\xC5\xE9\xC7\xE0\xC5\xD7\xCD\xA1\xE0\xB5\xC3\xD5\xC2\xC1\xA4\xD3\xCA\xD1\xE8\xA7\xA1\xE8\xCD\xB9\xA1\xB4\xC3\xD1\xB9";
    static const char ActivityLevel[] = "\xE0\xC5\xE0\xC7\xC5 0 \xE3\xAA\xE9\xE4\xB4\xE9\xB7\xD8\xA1\xE0\xC5\xE0\xC7\xC5 \xCA\xA1\xD4\xC5 0 \xE3\xAA\xE9\xCA\xA1\xD4\xC5\xB7\xD5\xE8\xE0\xC3\xD5\xC2\xB9\xB7\xD1\xE9\xA7\xCB\xC1\xB4";
    static const char ActivitySchool[] = "\xCA\xB6\xD2\xBA\xD1\xB9 0 \xB7\xD8\xA1\xBD\xE8\xD2\xC2, 1 SG, 2 MP, 3 PHX";
    static const char ActivityRole[] = "\xBA\xB7\xBA\xD2\xB7 1 \xC3\xD8\xA1, 2 \xC3\xD1\xBA, 3 \xBB\xE8\xC7\xB9, 4 \xA4\xD8\xC1\xE0\xAA\xD4\xA7";
    static const char ActivityTarget[] = "\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2 0 \xCD\xD1\xB5\xE2\xB9\xC1\xD1\xB5\xD4, 1 \xC8\xD1\xB5\xC3\xD9, 2 Tower, 3 Crystal";
    static const char Plan[] = "\xE0\xB5\xC3\xD5\xC2\xC1\xBB\xC5\xE8\xCD\xC2 AI";
    static const char Order[] = "\xE0\xBB\xC5\xD5\xE8\xC2\xB9\xA4\xD3\xCA\xD1\xE8\xA7 AI";
    static const char Offense[] = "\xC3\xD8\xA1";
    static const char Defense[] = "\xC3\xD1\xBA";
    static const char Disrupt[] = "\xBB\xE8\xC7\xB9";
    static const char Hold[] = "\xA4\xD8\xC1\xE0\xAA\xD4\xA7";
    static const char Level[] = "\xE0\xC5\xE0\xC7\xC5";
    static const char Skill[] = "\xCA\xA1\xD4\xC5\xCA\xD9\xA7\xCA\xD8\xB4";
    static const char School[] = "\xCA\xB6\xD2\xBA\xD1\xB9";
    static const char Role[] = "\xBA\xB7\xBA\xD2\xB7";
    static const char Target[] = "\xE0\xBB\xE9\xD2\xCB\xC1\xD2\xC2";

    inline const Category* Categories()
    {
        static const Entry category0[] = {
            { "/dsp", "/dsp <off|console|fps|gate|player|allplayer|event>", 20 },
            { "/profile", "/profile <on|off>", 20 },
            { "/chatlog", "/chatlog <on|off> <normal|private|party|guild|toall|alliance|system|all>", 20 },
            { "/goldchar", "/goldchar", 20 },
            { "/goldlocker", "/goldlocker", 20 },
            { "/shop_info", "/shop_info", 20 },
            { "/shop_info MID SID", "/shop_info <itemMid> <itemSid>", 20 },
            { "/gencode", "/gencode <ep> <cp> <price>", 20 },
            { "/viewcode", "/viewcode <code>", 20 },
            { "/getproc", "/getproc <name>", 20 },
            { "/gmc", "/gmc", 20 },
            { "/?", "/?", 20 },
        };
        static const Entry category1[] = {
            { "/move2gate", "/move2gate <gate>", 20 },
            { "/move2pos", "/move2pos <mapMid> <mapSid> <x> <y>", 20 },
            { "/move2char_cn", "/move2char_cn <name>", 20 },
            { "/move2char_ci", "/move2char_ci <charId>", 20 },
            { "/m2mp", "/m2mp <mapMid> <mapSid> <x> <y>", 20 },
            { "/genparty", "/genparty <name>", 30 },
            { "/genchar_cn", "/genchar_cn <name>", 30 },
            { "/genchar_ci", "/genchar_ci <charId>", 30 },
            { "/visible", "/visible <none|off|on>", 20 },
            { "/charinfo_cn", "/charinfo_cn <name>", 20 },
            { "/charinfo_ci", "/charinfo_ci <charId>", 20 },
        };
        static const Entry category2[] = {
            { "/chatblock_ua", "/chatblock_ua <account> <minutes>", 20 },
            { "/chatblock_cn", "/chatblock_cn <name> <minutes>", 20 },
            { "/chatblock_ci", "/chatblock_ci <charId> <minutes>", 20 },
            { "/kick_cn", "/kick_cn <name>", 20 },
            { "/kick_ci", "/kick_ci <charId>", 20 },
            { "/kwreason", "/kwreason <name> <reasonId>", 20 },
            { "&", "&<message>", 20 },
            { "/warning_msg", "/warning_msg <on|off>", 20 },
            { "/setvend_on", "/setvend_on", 20 },
            { "/setvend_off", "/setvend_off", 20 },
            { "/setmega_on", "/setmega_on", 20 },
            { "/setmega_off", "/setmega_off", 20 },
        };
        static const Entry category3[] = {
            { "/slotbegin", "/slotbegin <minLevel> <maxLevel> <maxChars> <itemMid> <itemSid>", 30 },
            { "/slotend", "/slotend", 20 },
            { "/weather", "/weather <clear|rain|snow|spore|leave>", 20 },
            { "/time", "/time <hour>", 20 },
            { "/month", "/month <month>", 20 },
#if !defined(CH_PARAM_USEGAIN)
            { "/bonus", "/bonus <minLevel> <maxLevel> <playTime> <busterTime> <expRate> <itemRate>", 20 },
#endif
            { "/bonus_end", "/bonus_end", 20 },
            { "/eventexp_begin", "/eventexp_begin <rate>", 20 },
            { "/eventexp_end", "/eventexp_end", 20 },
            { "/eventitem_begin", "/eventitem_begin <rate>", 20 },
            { "/eventitem_end", "/eventitem_end", 20 },
            { "/eventmoney_begin", "/eventmoney_begin <rate>", 20 },
            { "/eventmoney_end", "/eventmoney_end", 20 },
            { "/event_ex_begin", "/event_ex_begin <speed|aspeed|attack> <value>", 20 },
            { "/event_ex_end", "/event_ex_end <speed|aspeed|attack>", 20 },
            { "/pvp", "/pvp <tw|sw|rr|cw|cdm|ctf|emp|mh|abyss>", 20 },
        };
        static const Entry category4[] = {
            { "/mob_gen", "/mob_gen <mobMid> <mobSid> <x> <y>", 20 },
            { "/mob_gen_ex", "/mob_gen_ex <mobMid> <mobSid> <mapMid> <mapSid> <x> <y> <range> <count> <thisChannel>", 20 },
            { "/mob_del", "/mob_del <mobMid> <mobSid>", 20 },
            { "/mob_del_ex", "/mob_del_ex <mobMid> <mobSid> <mapMid> <mapSid> <thisChannel>", 20 },
            { "/lev_new", "/lev_new <file.lev>", 20 },
            { "/lev_del", "/lev_del", 20 },
            { "/where_npc", "/where_npc <mobMid> <mobSid>", 20 },
            { "/crow_list", "/crow_list <mob|npc>", 20 },
            { "/itemhold", "/itemhold <on|off>", 20 },
            { "/km", "/km <itemMid> <itemSid> <gmPass> <amount>", 20 },
#if defined(_RELEASED)
            { "/showmethemoney", "/showmethemoney <amount>", 20 },
#endif
        };
        static const Entry category5[] = {
            { "/pow", "/pow <points>", 20 },
            { "/dex", "/dex <points>", 20 },
            { "/spi", "/spi <points>", 20 },
            { "/str", "/str <points>", 20 },
            { "/sta", "/sta <points>", 20 },
            { "/autopotion_delay", "/autopotion_delay <milliseconds>", 20 },
            { "/bighead", "/bighead <on|off>", 20 },
            { "/bighand", "/bighand <on|off>", 20 },
            { "/pk_mode", "/pk_mode <on|off>", 20 },
            { "/offline_bot", "/offline_bot", 20 },
            { "/offline_afk", "/offline_afk", 20 },
            { "/spy", "/spy <name|off>", 22 },
        };
        static const Entry category6[] = {
            { "/ranlife_status", "/ranlife_status", 30 },
            { "/ranlife_list", "/ranlife_list <page>", 30 },
            { "/ranlife_hunt", "/ranlife_hunt <count> <mapMid> <mapSid> <radius>", 30 },
            { "/ranlife_hunt_stop", "/ranlife_hunt_stop <mapMid> <mapSid>", 30 },
            { "/ranlife_shop", "/ranlife_shop <count>", 30 },
            { "/ranlife_shop_stop", "/ranlife_shop_stop", 30 },
            { "/ranlife_afk", "/ranlife_afk <count>", 30 },
            { "/ranlife_afk_stop", "/ranlife_afk_stop", 30 },
            { "/ranlife_create", "/ranlife_create <templateCharId> <count>", 30 },
            { "/ranlife_create_auto", "/ranlife_create_auto <total>", 30 },
            { "/ranlife_start", "/ranlife_start <count>", 30 },
            { "/ranlife_stop", "/ranlife_stop", 30 },
        };
        static const Entry category7[] = {
            { "/ranlife_event_plan", "/ranlife_event_plan <count> <mapMid> <mapSid> <level> <skillTier> <school> <role> <target>", 30 },
            { "/ranlife_event_order", "/ranlife_event_order <mapMid> <mapSid> <school> <role> <target> <skillTier>", 30 },
            { "/ranlife_party", "/ranlife_party <count> <partySize> <mapMid> <mapSid>", 30 },
            { "/ranlife_guild", "/ranlife_guild <leader>", 30 },
            { "/ranlife_guild_status", "/ranlife_guild_status <leader>", 30 },
            { "/ranlife_pvp", "/ranlife_pvp <count> <mapMid> <mapSid>", 30 },
            { "/ranlife_objective", "/ranlife_objective <count> <mapMid> <mapSid> <target>", 30 },
            { "/ranlife_event_stop", "/ranlife_event_stop <mapMid> <mapSid>", 30 },
            { "/ranlife_control_status", "/ranlife_control_status <mapMid> <mapSid>", 30 },
        };
        static const Category categories[CATEGORY_COUNT] = {
            { "\xC3\xD0\xBA\xBA/\xB5\xC3\xC7\xA8\xCA\xCD\xBA", category0, sizeof(category0)/sizeof(category0[0]) },
            { "\xBC\xD9\xE9\xE0\xC5\xE8\xB9/\xC7\xD2\xC3\xEC\xBB", category1, sizeof(category1)/sizeof(category1[0]) },
            { "\xB4\xD9\xE1\xC5\xBC\xD9\xE9\xE0\xC5\xE8\xB9", category2, sizeof(category2)/sizeof(category2[0]) },
            { "\xA1\xD4\xA8\xA1\xC3\xC3\xC1/\xE2\xC5\xA1", category3, sizeof(category3)/sizeof(category3[0]) },
            { "\xC1\xCD\xB9\xCA\xE0\xB5\xCD\xC3\xEC/\xE4\xCD\xE0\xB7\xE7\xC1", category4, sizeof(category4)/sizeof(category4[0]) },
            { "\xB5\xD1\xC7\xC5\xD0\xA4\xC3/\xC3\xD0\xBA\xBA\xE0\xCA\xC3\xD4\xC1", category5, sizeof(category5)/sizeof(category5[0]) },
            { "AI \xC5\xE8\xD2/\xC3\xE9\xD2\xB9", category6, sizeof(category6)/sizeof(category6[0]) },
            { "AI \xA1\xD4\xA8\xA1\xC3\xC3\xC1", category7, sizeof(category7)/sizeof(category7[0]) },
        };
        return categories;
    }
}
