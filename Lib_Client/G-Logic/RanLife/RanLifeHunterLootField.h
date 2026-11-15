#pragma once
class GLChar;
class GLGaeaServer;
struct SITEMCUSTOM;
struct SITEM;
namespace RanLife
{
    // Field-thread native adapters. No item creation, stat/grade assignment,
    // player quickslots or success-rate override is performed here.
    bool MaintainHunterLoot(GLGaeaServer& field,GLChar& actor,unsigned long now);
    __int64 HunterEquipmentScore(const SITEMCUSTOM& custom,const SITEM& item);
    unsigned HunterJewelrySlot(GLChar& actor,bool ring);
    bool HunterKeepLoot(GLChar& actor,const SITEMCUSTOM& custom);
    bool IsCommerceBusy(const GLChar& actor);
}
