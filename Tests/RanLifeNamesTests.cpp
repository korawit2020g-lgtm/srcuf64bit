#include "../Lib_Client/G-Logic/RanLife/RanLifeNames.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>

namespace
{
    unsigned int checks = 0;
    void Check(bool condition, const char* label)
    {
        ++checks;
        if (!condition) { fprintf(stderr, "FAIL: %s\n", label); exit(1); }
    }

    struct NameInUse
    {
        const std::vector<std::string>& used;
        explicit NameInUse(const std::vector<std::string>& names) : used(names) {}
        bool operator()(const char* name) const
        {
            for (size_t i = 0; i < used.size(); ++i)
                if (RanLife::Names::Equal(used[i].c_str(), name)) return true;
            return false;
        }
    };

    void Catalog()
    {
        using namespace RanLife::Names;
        Check(Count() == 500, "all supplied names retained");
        Check(At(Count()) == NULL, "out-of-range catalog access");
        Check(At(static_cast<size_t>(-1)) == NULL, "wrapped catalog index");
        for (size_t i = 0; i < Count(); ++i)
        {
            Check(At(i) != NULL && At(i)[0] != 0, "nonempty catalog entry");
            Check(strlen(At(i)) <= MaximumBytes, "legacy name byte limit");
            for (size_t j = 0; j < i; ++j)
                Check(!Equal(At(i), At(j)), "unique names ignoring ASCII case");
        }
        Check(strcmp(At(6), "FiL`Poom") == 0, "literal backtick preserved");
        Check(strcmp(At(13), "mfzGoi") == 0, "ASCII spelling preserved");
        Check(Equal("LiLnIi", "lilNii"), "ASCII case-fold collision");
        Check(!Equal("LilNii", "LilNii2"), "no prefix collision");
        Check(Equal(NULL, NULL), "null comparison");
        Check(!Equal(NULL, ""), "null is not empty string");
    }

    void Selection()
    {
        using namespace RanLife::Names;
        std::vector<std::string> used;
        char output[33] = {0};
        for (size_t i = 0; i < Count(); ++i)
        {
            Check(Select(NameInUse(used), output, sizeof(output)), "available name selected");
            const size_t expected = i == 0 ? PreferredIndex : (i == PreferredIndex ? 0 : i);
            Check(strcmp(output, At(expected)) == 0, "preferred then original catalog order");
            Check(!NameInUse(used)(output), "never reuse active name");
            used.push_back(output);
        }
        Check(!Select(NameInUse(used), output, sizeof(output)), "exhausted catalog fails closed");
        Check(output[0] == 0, "exhaustion does not retain stale name");

        used.clear();
        used.push_back(At(PreferredIndex));
        used.push_back(At(0)); // A human's name also blocks this pool entry.
        Check(Select(NameInUse(used), output, sizeof(output)), "skip active human/AI names");
        Check(strcmp(output, At(2)) == 0, "occupied catalog names are not selected");
        used.clear();
        Check(Select(NameInUse(used), output, sizeof(output)), "released name can be reused");
        Check(strcmp(output, At(PreferredIndex)) == 0, "no hidden counter or restart state");
    }

    void Buffers()
    {
        using namespace RanLife::Names;
        std::vector<std::string> used;
        Check(!Select(NameInUse(used), NULL, 33), "null destination rejected");
        for (size_t capacity = 0; capacity <= 33; ++capacity)
        {
            char storage[35];
            memset(storage, 0x5A, sizeof(storage));
            const bool selected = Select(NameInUse(used), storage + 1, capacity);
            Check(storage[0] == 0x5A, "leading canary unchanged");
            for (size_t i = 1 + capacity; i < sizeof(storage); ++i)
                Check(storage[i] == 0x5A, "no write past destination capacity");
            if (selected)
            {
                Check(strlen(storage + 1) < capacity, "whole name plus terminator fits");
                Check(!NameInUse(used)(storage + 1), "selected name available");
            }
            else if (capacity)
                Check(storage[1] == 0, "failure clears writable destination");
        }
    }

    void PopulationNames()
    {
        using namespace RanLife::Names;
        std::vector<std::string> generated;
        char output[33] = {0};
        for (size_t i = 0; i < 500; ++i)
        {
            Check(Generate(i, output, sizeof(output)), "generate population name");
            Check(strlen(output) <= MaximumBytes, "generated name respects byte limit");
            for (size_t j = 0; j < generated.size(); ++j)
                Check(!Equal(output, generated[j].c_str()), "500 generated names are unique");
            Check(strcmp(output, At(i)) == 0, "population ordinal keeps exact supplied name");
            generated.push_back(output);
        }
        Check(strcmp(generated[0].c_str(), At(0)) == 0, "first generation keeps exact spelling");
        Check(strcmp(generated[499].c_str(), At(499)) == 0, "500th exact name retained");
        Check(!Generate(500, output, sizeof(output)) && output[0] == 0,
            "population limit fails closed");
    }
}

int main()
{
    Catalog();
    Selection();
    Buffers();
    PopulationNames();
    printf("Ran Life Names: PASS (%u checks, 500 names, Windows-874 bytes)\n", checks);
    return 0;
}
