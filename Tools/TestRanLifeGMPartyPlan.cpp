#include "../Lib_Network/RanLifeGMPartyPlan.h"
#include <cstdio>
#include <cstdlib>

static unsigned checks=0;
static void Require(bool value,const char* name)
{ ++checks; if (!value) { std::printf("FAIL %s\n",name); std::exit(1); } }

static RanLife::GMPartyMember Member(unsigned user,unsigned school=0,unsigned level=135)
{
    RanLife::GMPartyMember m;
    m.user=m.character=user; m.slot=user-20000; m.generation=3;
    m.map=27; m.field=0; m.channel=0; m.level=level; m.school=school;
    m.agentClient=0xe0000000U+m.slot; m.gaea=1500+m.slot; m.fieldSlot=1200+m.slot;
    return m;
}

int main()
{
    using namespace RanLife;
    std::vector<GMPartyMember> candidates;
    for (unsigned i=0;i<20;++i) candidates.push_back(Member(20050+i));
    std::vector<GMPartyGroup> groups;
    Require(BuildGMPartyGroups(candidates,19,8,false,10,groups),"8-member plan valid");
    Require(groups.size()==2 && groups[0].members.size()==8 && groups[1].members.size()==8,
        "only full requested groups selected; 3 requested leftovers omitted");
    GMPartyPlans plans;
    Require(plans.Queue(groups) && plans.MemberCount()==16 && plans.GroupCount()==2,"queue reserves 16 distinct identities");
    const GMPartyMember leader=groups[0].members[0], member=groups[0].members[1];
    Require(plans.TargetSize(leader,2)==8,"GM size8 overrides normal random target2");
    Require(plans.TargetSize(member,5)==0,"reserved follower cannot become another leader");
    Require(plans.AllowsInvite(leader,member),"selected leader can invite its exact follower");
    Require(!plans.AllowsInvite(leader,groups[1].members[1]),"another selected cohort cannot be absorbed");
    Require(!plans.AllowsInvite(leader,candidates[19]),"unselected AI cannot join reserved cohort");
    Require(!plans.AllowsInvite(candidates[19],member),"unplanned leader cannot pull reserved follower");
    Require(!plans.AllowsInvite(member,leader),"follower cannot reverse cohort leadership");
    Require(!plans.AllowsInvite(leader,leader),"cannot invite self");
    Require(plans.AllowsMember(leader,leader),"leader validates as an existing selected member");
    Require(plans.TargetSize(candidates[19],5)==5,"unplanned AI retains original automatic size");
    Require(plans.AllowsInvite(candidates[18],candidates[19]),"unplanned pair retains original automatic routing");

    GMPartyMember changed=member;
    ++changed.generation; Require(!plans.AllowsInvite(leader,changed),"reused user with new generation rejected");
    changed=member; ++changed.slot; Require(!plans.AllowsInvite(leader,changed),"virtual slot change rejected");
    changed=member; ++changed.agentClient; Require(!plans.AllowsInvite(leader,changed),"client binding change rejected");
    changed=member; ++changed.gaea; Require(!plans.AllowsInvite(leader,changed),"Gaea binding change rejected");
    changed=member; ++changed.fieldSlot; Require(!plans.AllowsInvite(leader,changed),"Field slot change rejected");
    changed=member; changed.map=30; Require(!plans.AllowsInvite(leader,changed),"map change rejected");
    changed=member; ++changed.field; Require(!plans.AllowsInvite(leader,changed),"Field change rejected");
    changed=member; ++changed.channel; Require(!plans.AllowsInvite(leader,changed),"channel change rejected");
    changed=member; changed.user=changed.character=152; Require(!plans.AllowsInvite(leader,changed),"real player identity rejected");

    const unsigned before=plans.MemberCount();
    std::vector<GMPartyGroup> conflicting;
    GMPartyGroup valid; valid.members.push_back(candidates[18]); valid.members.push_back(candidates[19]);
    conflicting.push_back(valid); conflicting.push_back(groups[0]);
    Require(!plans.Queue(conflicting) && plans.MemberCount()==before && !plans.Find(candidates[18].user),
        "multi-group queue conflict rolls back every new reservation");
    plans.RemoveUser(member.user);
    Require(!plans.Find(leader.user) && plans.GroupCount()==1,"teardown of any member cancels whole cohort without native-party mutation");
    std::vector<GMPartyMember> live=groups[1].members;
    Require(plans.Prune(live)==0 && plans.GroupCount()==1,"unchanged complete bindings survive refresh");
    ++live[3].generation;
    Require(plans.Prune(live)==1 && plans.GroupCount()==0,"one stale binding removes entire cohort");

    std::vector<GMPartyMember> schools;
    for (unsigned i=0;i<3;++i) schools.push_back(Member(20100+i,0));
    for (unsigned i=0;i<3;++i) schools.push_back(Member(20110+i,1));
    Require(BuildGMPartyGroups(schools,6,4,false,10,groups) && groups.empty(),"school restriction never filled with outside-school member");
    Require(BuildGMPartyGroups(schools,6,4,true,10,groups) && groups.size()==1,"native cross-school option allows one full mixed group");
    schools[0].level=100;
    Require(BuildGMPartyGroups(schools,6,3,false,10,groups) && groups.size()==1 && groups[0].members[0].school==1,
        "incomplete low-level cohort does not prevent another compatible cohort");
    Require(BuildGMPartyGroups(candidates,2,8,false,10,groups) && groups.empty(),"requested less than group size queues none");
    Require(!BuildGMPartyGroups(candidates,451,2,false,10,groups),"count over450 rejected");
    Require(!BuildGMPartyGroups(candidates,20,1,false,10,groups),"one-person size rejected");
    Require(!BuildGMPartyGroups(candidates,20,9,false,10,groups),"size over native8 cap rejected");
    GMPartyGroup duplicate; duplicate.members.push_back(candidates[0]); duplicate.members.push_back(candidates[0]);
    conflicting.clear(); conflicting.push_back(duplicate);
    Require(!plans.Queue(conflicting),"duplicate user cannot occupy two cohort seats");
    duplicate.members[1]=candidates[1]; duplicate.members[1].gaea=duplicate.members[0].gaea;
    conflicting[0]=duplicate;
    Require(!plans.Queue(conflicting),"two identities sharing one Gaea binding rejected");
    std::vector<GMPartyMember> maximum;
    for (unsigned i=0;i<450;++i) maximum.push_back(Member(20050+i));
    Require(BuildGMPartyGroups(maximum,450,2,false,10,groups) && groups.size()==225,"450 hunters form225 full pairs");
    Require(plans.Queue(groups) && plans.MemberCount()==450,"store bounded at450 distinct hunters");
    std::printf("PASS %u GM AI party-plan policy assertions\n",checks);
    return 0;
}
