#include <afx.h>
#include "../Lib_Engine/Common/Rijndael.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

// Read-only inspection of the native encrypted map list. No game/DB startup.
int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 3;
    int version = 0;
    input.read(reinterpret_cast<char*>(&version), sizeof(version));
    std::vector<char> bytes((std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>());
    if (version < 1 || version > CRijndael::VERSION || bytes.empty() ||
        bytes.size() % CRijndael::BS16) return 4;
    CRijndael cipher;
    cipher.Initialize(version, CRijndael::sm_Version[version-1].c_str(),
        CRijndael::sm_KeyLength[version-1], CRijndael::sm_chain0,
        CRijndael::sm_KeyLength[version-1]);
    cipher.DecryptEx(&bytes[0], static_cast<int>(bytes.size()));
    const std::string text(bytes.begin(), bytes.end());
    if (text.find("[MAP_LIST]") == std::string::npos) return 5;
    size_t at = 0;
    while (at < text.size())
    {
        const size_t end = text.find('\n', at);
        const std::string line = text.substr(at, end == std::string::npos ? end : end-at);
        if (line.find("MAP") != std::string::npos && line.find('=') != std::string::npos)
        {
            const int count = MultiByteToWideChar(874, 0, line.c_str(), -1, NULL, 0);
            std::vector<wchar_t> wide(count);
            MultiByteToWideChar(874, 0, line.c_str(), -1, &wide[0], count);
            const int length = WideCharToMultiByte(CP_UTF8, 0, &wide[0], -1, NULL, 0, NULL, NULL);
            std::vector<char> utf8(length);
            WideCharToMultiByte(CP_UTF8, 0, &wide[0], -1, &utf8[0], length, NULL, NULL);
            std::cout << &utf8[0] << '\n';
        }
        if (end == std::string::npos) break;
        at = end+1;
    }
    return 0;
}
