#ifndef RANLIFE_GM_PARTY_PLAN_H
#define RANLIFE_GM_PARTY_PLAN_H

#include "../Lib_Client/G-Logic/RanLife/RanLife.h"
#include <vector>

// Agent-owned runtime intent, never a wire or database structure.
// A plan reserves complete AI-only cohorts; it does not create native parties.
namespace RanLife
{
    struct GMPartyMember
    {
        UInt32 user, character, slot, generation, map, field;
        UInt32 agentClient, gaea, fieldSlot, level, school;
        int channel;
        GMPartyMember() : user(0), character(0), slot(0), generation(0),
            map(0), field(0), agentClient(0), gaea(0), fieldSlot(0),
            level(0), school(0), channel(-1) {}

        bool Valid() const
        {
            return user>=20050U && user<=20499U && character==user &&
                slot && generation && channel>=0 &&
                (map&65535U)!=65535U && (map>>16)!=65535U &&
                field!=0xffffffffU && agentClient>0xe0000000U &&
                agentClient<=0xe00001f4U && gaea!=0xffffffffU &&
                fieldSlot!=0xffffffffU;
        }
        bool SameFence(const GMPartyMember& other) const
        {
            return Valid() && other.Valid() && user==other.user &&
                character==other.character && slot==other.slot &&
                generation==other.generation && map==other.map &&
                field==other.field && channel==other.channel &&
                agentClient==other.agentClient && gaea==other.gaea &&
                fieldSlot==other.fieldSlot;
        }
    };

    struct GMPartyGroup
    {
        std::vector<GMPartyMember> members;
        const GMPartyMember* Find(UInt32 user) const
        {
            for (size_t i=0;i<members.size();++i)
                if (members[i].user==user) return &members[i];
            return 0;
        }
    };

    inline bool GMPartyPairCompatible(const GMPartyMember& master,
        const GMPartyMember& target, bool crossSchool, UInt32 levelGap)
    {
        if (!master.Valid() || !target.Valid() || master.user==target.user ||
            master.map!=target.map || master.field!=target.field ||
            master.channel!=target.channel ||
            (!crossSchool && master.school!=target.school)) return false;
        const UInt32 gap=master.level>target.level ?
            master.level-target.level : target.level-master.level;
        return gap<=levelGap;
    }

    inline bool BuildGMPartyGroups(const std::vector<GMPartyMember>& candidates,
        UInt32 requested, UInt32 size, bool crossSchool, UInt32 levelGap,
        std::vector<GMPartyGroup>& groups)
    {
        groups.clear();
        if (requested<2 || requested>450 || size<2 || size>8) return false;
        const UInt32 maximumGroups=requested/size;
        std::vector<bool> used(candidates.size(),false);
        for (size_t leader=0;leader<candidates.size() && groups.size()<maximumGroups;++leader)
        {
            if (used[leader] || !candidates[leader].Valid()) continue;
            GMPartyGroup group;
            std::vector<size_t> indices;
            group.members.push_back(candidates[leader]); indices.push_back(leader);
            for (size_t i=0;i<candidates.size() && group.members.size()<size;++i)
            {
                if (used[i] || !GMPartyPairCompatible(candidates[leader],
                    candidates[i],crossSchool,levelGap)) continue;
                bool duplicate=false;
                for (size_t j=0;j<group.members.size();++j)
                    if (group.members[j].user==candidates[i].user) duplicate=true;
                if (!duplicate) { group.members.push_back(candidates[i]); indices.push_back(i); }
            }
            if (group.members.size()!=size) continue; // Never reserve a partial cohort.
            for (size_t i=0;i<indices.size();++i) used[indices[i]]=true;
            groups.push_back(group);
        }
        return true;
    }

    class GMPartyPlans
    {
    public:
        const GMPartyGroup* Find(UInt32 user) const
        {
            for (size_t i=0;i<m_groups.size();++i)
                if (m_groups[i].Find(user)) return &m_groups[i];
            return 0;
        }
        const std::vector<GMPartyGroup>& Groups() const { return m_groups; }
        UInt32 GroupCount() const { return UInt32(m_groups.size()); }
        UInt32 MemberCount() const
        {
            UInt32 count=0;
            for (size_t i=0;i<m_groups.size();++i) count+=UInt32(m_groups[i].members.size());
            return count;
        }
        bool Queue(const std::vector<GMPartyGroup>& groups)
        {
            GMPartyPlans staged=*this;
            for (size_t i=0;i<groups.size();++i)
                if (!staged.Add(groups[i])) return false;
            m_groups.swap(staged.m_groups);
            return true;
        }
        void RemoveUser(UInt32 user)
        {
            for (size_t i=0;i<m_groups.size();++i)
                if (m_groups[i].Find(user)) { m_groups.erase(m_groups.begin()+i); return; }
        }
        UInt32 Prune(const std::vector<GMPartyMember>& current)
        {
            UInt32 removed=0;
            for (size_t i=0;i<m_groups.size();)
            {
                bool valid=true;
                for (size_t j=0;j<m_groups[i].members.size() && valid;++j)
                {
                    bool matched=false;
                    for (size_t k=0;k<current.size();++k)
                        if (m_groups[i].members[j].SameFence(current[k])) { matched=true; break; }
                    if (!matched) valid=false;
                }
                if (valid) ++i;
                else { m_groups.erase(m_groups.begin()+i); ++removed; }
            }
            return removed;
        }
        UInt32 TargetSize(const GMPartyMember& master, UInt32 fallback) const
        {
            if (!master.Valid()) return 0;
            const GMPartyGroup* group=Find(master.user);
            if (!group) return fallback;
            return group->members[0].SameFence(master) ? UInt32(group->members.size()) : 0;
        }
        bool AllowsMember(const GMPartyMember& master, const GMPartyMember& member) const
        {
            if (!master.Valid() || !member.Valid()) return false;
            const GMPartyGroup* group=Find(master.user);
            const GMPartyGroup* other=Find(member.user);
            if (!group) return other==0; // Random parties cannot absorb reserved members.
            const GMPartyMember* selected=group->Find(member.user);
            return group==other && group->members[0].SameFence(master) &&
                selected && selected->SameFence(member);
        }
        bool AllowsInvite(const GMPartyMember& master, const GMPartyMember& target) const
        { return master.user!=target.user && AllowsMember(master,target); }

    private:
        bool Add(const GMPartyGroup& group)
        {
            if (group.members.size()<2 || group.members.size()>8 ||
                MemberCount()+group.members.size()>450) return false;
            const GMPartyMember& leader=group.members[0];
            for (size_t i=0;i<group.members.size();++i)
            {
                const GMPartyMember& member=group.members[i];
                if (!member.Valid() || Find(member.user) || member.map!=leader.map ||
                    member.field!=leader.field || member.channel!=leader.channel) return false;
                for (size_t j=0;j<i;++j)
                    if (group.members[j].user==member.user ||
                        group.members[j].slot==member.slot ||
                        group.members[j].agentClient==member.agentClient ||
                        group.members[j].gaea==member.gaea ||
                        group.members[j].fieldSlot==member.fieldSlot) return false;
            }
            m_groups.push_back(group);
            return true;
        }
        std::vector<GMPartyGroup> m_groups;
    };
}
#endif
