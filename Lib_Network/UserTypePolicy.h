#ifndef USER_TYPE_POLICY_H
#define USER_TYPE_POLICY_H

// Only explicitly assigned account types have privilege ranks.
// Merchant (2) has exactly the common-user privilege rank (0).
inline int UserPrivilegeRank(unsigned long type)
{
    switch (type)
    {
    case 0: case 2: return 0;
    case 1: return 1;
    case 10: return 10;
    case 19: return 19;
    case 20: return 20;
    case 21: return 21;
    case 22: return 22;
    case 30: return 30;
    default: return -1;
    }
}
#endif
