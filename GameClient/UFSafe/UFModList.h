/*ufdev safe*/
//==============================================================================
//  UF Safe - known-good CRC list for game DLL files (anti DLL-replacement).
//
//  PASTE the output of the ufcrcgen tool below (one line per DLL). UF Safe
//  verifies, at runtime, that each *currently-loaded* DLL whose name is listed
//  here still matches its embedded CRC. If a cheater overwrites/trojans one of
//  the game's own DLL files, its CRC changes -> detected (UF_DLL_TAMPER).
//
//  Rules:
//   * List only DLLs that ship with the game and do NOT change between builds.
//     (Do NOT list Windows/system DLLs - they differ per machine/patch level.)
//   * RE-RUN ufcrcgen and update these values every time you rebuild/patch a
//     listed DLL, otherwise it will false-positive.
//   * Names are matched case-insensitively against the loaded module name.
//   * CRC32 = zlib/standard (poly 0xEDB88320) - the same ufcrcgen prints.
//
//  Example (replace with your real values from ufcrcgen):
//     { "Lib_Engine.dll", 0x1a2b3c4d },
//     { "EGameEncrypt.dll", 0x9f8e7d6c },
//==============================================================================
#ifndef UFSAFE_MODLIST_H
#define UFSAFE_MODLIST_H

struct UFModHash
{
    const char*   name;   // DLL file name (no path), e.g. "Lib_Engine.dll"
    unsigned long crc;    // known-good CRC32 of the file (from ufcrcgen)
};

// >>> PASTE ufcrcgen OUTPUT BETWEEN THE MARKERS <<<
static const UFModHash s_modHashes[] =
{
    // --- ufcrcgen begin ---
    // NOTE: computed from the copies in Lib_Network/. VERIFY these equal the DLL
    // files actually shipped next to MiniA.exe (re-run ufcrcgen on the live client
    // folder if unsure) - otherwise this will false-positive. Re-gen after any rebuild.
    { "DaumCrypt.DLL",      0x51d0eb31 },   // size 45056
    { "EGameEncrypt.dll",   0xe2d4b10d },   // size 36864
    { "MyRossoEncrypt.dll", 0xb64d56ff },   // size 94208
    // --- ufcrcgen end ---
    { 0, 0 }   // sentinel - keep last
};

#endif // UFSAFE_MODLIST_H
