#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace GMConsoleHuntQuick
{
    enum { PAGE_SIZE = 16 };
    struct MapEntry
    {
        unsigned mainId, subId;
        std::string name;
        bool operator<(const MapEntry& other) const
        {
            return mainId < other.mainId ||
                (mainId == other.mainId && subId < other.subId);
        }
    };
    inline bool Allowed(unsigned mainId, unsigned subId)
    {
        return mainId < 65535U && subId < 65535U &&
            !(mainId == 22U && subId == 0U);
    }
    template<class MapTable>
    void Snapshot(const MapTable& source, std::vector<MapEntry>& result)
    {
        std::vector<MapEntry> entries;
        for (typename MapTable::const_iterator it=source.begin(); it!=source.end(); ++it)
        {
            const typename MapTable::mapped_type& node=it->second;
            const unsigned mainId=node.sNativeID.wMainID, subId=node.sNativeID.wSubID;
            if (!Allowed(mainId,subId)) continue;
            MapEntry entry;
            entry.mainId=mainId; entry.subId=subId; entry.name=node.strMapName;
            entries.push_back(entry);
        }
        std::sort(entries.begin(),entries.end());
        result.swap(entries);
    }
    inline size_t PageCount(size_t count)
    {
        return count / PAGE_SIZE + (count % PAGE_SIZE != 0 ? 1 : 0);
    }
    inline size_t ClampPage(size_t page, size_t count)
    {
        const size_t pages=PageCount(count);
        return pages == 0 ? 0 : (page < pages ? page : pages-1);
    }
    inline bool Pick(const std::vector<MapEntry>& entries, size_t page, size_t slot, MapEntry& result)
    {
        if (slot >= PAGE_SIZE || page >= PageCount(entries.size())) return false;
        const size_t index=page*PAGE_SIZE+slot;
        if (index >= entries.size()) return false;
        result=entries[index];
        return true;
    }
    template<class String>
    bool BuildCommand(unsigned count, const MapEntry& map, String& result)
    {
        if (count < 1U || count > 450U || !Allowed(map.mainId,map.subId)) return false;
        result.Format("/ranlife_hunt %u %u %u 150",count,map.mainId,map.subId);
        return true;
    }
}