#include <cstdio>
#include "../Lib_Client/G-Logic/RanLife/RanLife.h"

int main()
{
    unsigned int counts[RanLife::PERSONALITY_COUNT] = {0};
    bool scaleBuckets[13] = {false};
    unsigned int checks = 0;
    for (unsigned int id=1; id<=500; ++id)
    {
        const RanLife::Personality first = RanLife::PersonalityFor(id);
        const RanLife::Personality second = RanLife::PersonalityFor(id);
        if (first != second || first >= RanLife::PERSONALITY_COUNT) return 1;
        ++counts[first];
        checks += 2;
    }
    for (unsigned int i=0; i<RanLife::PERSONALITY_COUNT; ++i)
    {
        if (!counts[i] || !RanLife::PersonalityName((RanLife::Personality)i)[0]) return 2;
        ++checks;
    }
    if (RanLife::PersonalityMinimumHealth(RanLife::PERSONALITY_CAUTIOUS) <=
        RanLife::PersonalityMinimumHealth(RanLife::PERSONALITY_AGGRESSIVE)) return 3;
    ++checks;

    for (unsigned int ordinal=0; ordinal<500; ++ordinal)
    {
        const float first = RanLife::AutoProfileScale(ordinal);
        const float second = RanLife::AutoProfileScale(ordinal);
        if (first != second || first < 0.879f || first > 1.121f) return 4;
        const unsigned int bucket = (unsigned int)((first - 0.88f) / 0.02f + 0.5f);
        if (bucket >= 13) return 5;
        scaleBuckets[bucket] = true;
        checks += 2;
    }
    for (unsigned int bucket=0; bucket<13; ++bucket)
    {
        if (!scaleBuckets[bucket]) return 6;
        ++checks;
    }
    std::printf("Ran Life M4 profile/personality tests: PASS (%u checks)\n", checks);
    return 0;
}
