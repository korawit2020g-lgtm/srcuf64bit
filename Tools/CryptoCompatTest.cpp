#include <afx.h>
#include "../Lib_Engine/Common/Rijndael.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "usage: CryptoCompatTest <encrypted-file>\n";
        return 2;
    }

    std::ifstream input(argv[1], std::ios::binary);
    if (!input)
    {
        std::cerr << "cannot open input\n";
        return 3;
    }

    int version = 0;
    input.read(reinterpret_cast<char*>(&version), sizeof(version));
    std::vector<char> encrypted((std::istreambuf_iterator<char>(input)),
                                std::istreambuf_iterator<char>());
    if (version < 1 || version > CRijndael::VERSION ||
        encrypted.empty() || (encrypted.size() % CRijndael::BS16) != 0)
    {
        std::cerr << "invalid encrypted file\n";
        return 4;
    }

    CRijndael cipher;
    cipher.Initialize(version,
                      CRijndael::sm_Version[version - 1].c_str(),
                      CRijndael::sm_KeyLength[version - 1],
                      CRijndael::sm_chain0,
                      CRijndael::sm_KeyLength[version - 1]);
    cipher.DecryptEx(&encrypted[0], static_cast<int>(encrypted.size()));

    const std::string decoded(encrypted.begin(), encrypted.end());
    if (decoded.find("[PERIOD]") == std::string::npos ||
        decoded.find("RAINRATE") == std::string::npos)
    {
        std::cerr << "decryption failed\n";
        return 5;
    }

    std::cout << "OK: version=" << version
              << ", bytes=" << encrypted.size()
              << ", section=[PERIOD], key=RAINRATE\n";
    return 0;
}
