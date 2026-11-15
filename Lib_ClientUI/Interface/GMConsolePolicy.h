#ifndef GM_CONSOLE_POLICY_H
#define GM_CONSOLE_POLICY_H

#include "../../Lib_Network/UserTypePolicy.h"
#include "GMConsoleText.h"
#include <string>
#include <vector>

// Client presentation rules only. The existing server remains authoritative.
namespace GMConsolePolicy
{
    enum { MAX_COMMAND = 255, MAX_HISTORY = 50, MAX_LOG_LINES = 200 };
    inline bool CanOpen(unsigned long role) { return UserPrivilegeRank(role) >= 20; }
    inline bool IsMaster(unsigned long role) { return UserPrivilegeRank(role) >= 30; }
    inline bool Number(const std::string& text, unsigned long minimum,
                       unsigned long maximum, unsigned long& value)
    {
        if (text.empty()) return false;
        unsigned long parsed = 0;
        for (std::string::size_type i=0; i<text.size(); ++i)
        {
            if (text[i] < '0' || text[i] > '9') return false;
            const unsigned long digit = static_cast<unsigned long>(text[i]-'0');
            if (digit > maximum || parsed > (maximum-digit)/10) return false;
            parsed = parsed*10+digit;
        }
        if (parsed < minimum) return false;
        value = parsed;
        return true;
    }

    inline std::string Trim(const std::string& text)
    {
        const std::string::size_type first = text.find_first_not_of(' ');
        if (first == std::string::npos) return std::string();
        const std::string::size_type last = text.find_last_not_of(' ');
        return text.substr(first, last - first + 1);
    }

    inline const char* Validate(unsigned long role, const std::string& text)
    {
        if (!CanOpen(role)) return GMConsoleText::Permission;
        if (text.empty()) return GMConsoleText::Empty;
        if (text.size() > MAX_COMMAND) return GMConsoleText::TooLong;
        for (std::string::size_type i = 0; i < text.size(); ++i)
            if (static_cast<unsigned char>(text[i]) < 32 || text[i] == 127)
                return GMConsoleText::ControlCharacters;
        if (text[0] != '/' && text[0] != '&') return GMConsoleText::Prefix;
        if (text.compare(0, 9, "/ranlife_") == 0 && !IsMaster(role))
            return GMConsoleText::Master;
        return 0;
    }

    struct Preset { const char* label; const char* command; bool master; };
    enum { PRESET_COUNT = 16 };
    inline const Preset* Presets()
    {
        static const Preset presets[PRESET_COUNT] = {
            {GMConsoleText::Preset01, "/ranlife_status", true},
            {GMConsoleText::Preset02, "/ranlife_list 1", true},
            {GMConsoleText::Preset03, "/ranlife_hunt 25 27 0 150", true},
            {GMConsoleText::Preset04, "/ranlife_hunt 25 30 0 150", true},
            {GMConsoleText::Preset05, "/ranlife_hunt 25 227 0 150", true},
            {GMConsoleText::Preset06, "/ranlife_shop 25", true},
            {GMConsoleText::Preset07, "/ranlife_afk 25", true},
            {GMConsoleText::Preset08, "/ranlife_hunt_stop 27 0", true},
            {GMConsoleText::Preset09, "/ranlife_shop_stop", true},
            {GMConsoleText::Preset10, "/ranlife_afk_stop", true},
            {GMConsoleText::Preset11, "/ranlife_stop", true},
            {GMConsoleText::Preset12, "/move2char_cn CharacterName", false},
            {GMConsoleText::Preset13, "/genchar_cn CharacterName", true},
            {GMConsoleText::Preset14, "/move2gate 100", false},
            {GMConsoleText::Preset15, "/move2pos 22 0 0 0", false},
            {GMConsoleText::Preset16, "/pvp abyss", false}
        };
        return presets;
    }

    class History
    {
    public:
        History() : m_cursor(0) {}
        void Clear() { m_items.clear(); m_cursor = 0; m_draft.clear(); }
        void Add(const std::string& command)
        {
            if (m_items.empty() || m_items.back() != command) m_items.push_back(command);
            if (m_items.size() > MAX_HISTORY) m_items.erase(m_items.begin());
            m_cursor = m_items.size(); m_draft.clear();
        }
        std::string Previous(const std::string& draft)
        {
            if (m_cursor == m_items.size()) m_draft = draft;
            if (m_cursor) --m_cursor;
            return m_items.empty() ? draft : m_items[m_cursor];
        }
        std::string Next()
        {
            if (m_cursor < m_items.size()) ++m_cursor;
            return m_cursor == m_items.size() ? m_draft : m_items[m_cursor];
        }
        size_t Size() const { return m_items.size(); }
    private:
        std::vector<std::string> m_items;
        size_t m_cursor;
        std::string m_draft;
    };
}
#endif
