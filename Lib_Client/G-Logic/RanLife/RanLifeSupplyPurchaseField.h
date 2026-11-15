#pragma once
class GLChar;class GLCrow;
namespace RanLife
{
    struct HunterNpcPurchaseCheck
    {
        const char* reason;
        unsigned long npcNative,item,activity,requiredActivity;
        __int64 price,contribution,requiredContribution;
        unsigned short pack,sizeX,sizeY;
        float pkRate,commission;
        bool space,pile;
        HunterNpcPurchaseCheck():reason("unchecked"),npcNative(0),item(0),activity(0),requiredActivity(0),
            price(0),contribution(0),requiredContribution(0),pack(0),sizeX(0),sizeY(0),
            pkRate(0),commission(0),space(false),pile(false){}
    };
    // Read-only preflight for exactly one canonical NPC pack. This grants no
    // permission: the native handler remains the final purchase consumer.
    bool CheckHunterNpcPurchase(GLChar& actor,GLCrow& npc,unsigned long tab,
        unsigned short x,unsigned short y,bool requireNearby,HunterNpcPurchaseCheck& result);
}
