/*ufdev safe*/
//==============================================================================
//  UF Safe - code integrity (anti code-patch / anti-bypass).
//  Computes a CRC32 of the executable's .text section at startup and rechecks
//  it periodically. Any patched instruction (e.g. NOP-ing a check, redirecting
//  a jump to bypass protection) changes the CRC and is reported.
//
//  Note: VS2003 EXEs are not relocated at runtime by default (/FIXED, no ASLR
//  on XP/2003), so the .text bytes are stable across runs at the load base.
//==============================================================================
#include "UFSafeInternal.h"
#include "UFModList.h"
#include <string.h>

namespace UFSafe
{
    // ---- compact CRC32 (poly 0xEDB88320), table built once -------------------
    static unsigned long s_crcTab[256];
    static int           s_crcTabReady = 0;

    static void Crc32InitTable()
    {
        if (s_crcTabReady) return;
        for (unsigned long i = 0; i < 256; ++i)
        {
            unsigned long c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            s_crcTab[i] = c;
        }
        s_crcTabReady = 1;
    }

    unsigned long Crc32Calc(const void* data, unsigned long len)
    {
        Crc32InitTable();
        const unsigned char* p = (const unsigned char*)data;
        unsigned long crc = 0xFFFFFFFFu;
        for (unsigned long i = 0; i < len; ++i)
            crc = s_crcTab[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
        return crc ^ 0xFFFFFFFFu;
    }

    // ---- locate our own .text section ---------------------------------------
    static unsigned char* s_textBase = 0;
    static unsigned long  s_textSize = 0;
    static unsigned long  s_textCrc  = 0;
    static int            s_haveText = 0;

    static void LocateText()
    {
        s_haveText = 0;

        HMODULE hMod = GetModuleHandleA(0);            // our EXE
        if (!hMod) return;

        BYTE* base = (BYTE*)hMod;
        IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
        if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;

        IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE) return;

        IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
        int n = nt->FileHeader.NumberOfSections;

        for (int i = 0; i < n; ++i)
        {
            // ".text" - match the executable-code section.
            if (memcmp(sec[i].Name, ".text", 5) == 0)
            {
                s_textBase = base + sec[i].VirtualAddress;
                s_textSize = sec[i].Misc.VirtualSize
                             ? sec[i].Misc.VirtualSize
                             : sec[i].SizeOfRawData;
                s_haveText = 1;
                return;
            }
        }
    }

    void IntegrityBaseline()
    {
#if UFCFG_INTEGRITY
        LocateText();
        if (s_haveText)
            s_textCrc = Crc32Calc(s_textBase, s_textSize);
#endif
    }

    int CheckIntegrity()
    {
#if UFCFG_INTEGRITY
        if (!s_haveText) return UF_OK;
        unsigned long now = Crc32Calc(s_textBase, s_textSize);
        if (now != s_textCrc)
            return UF_CODE_PATCH;
#endif
        return UF_OK;
    }

    //--------------------------------------------------------------------------
    // DLL file integrity: verify the on-disk file of a currently-loaded game DLL
    // still matches its embedded known-good CRC (UFModList.h). Catches a cheater
    // overwriting / trojanizing one of the game's own DLLs (same name & path,
    // which the path-based module baseline cannot detect).
    //
    // Only LOADED listed DLLs are checked (skip if not loaded -> no false hit on
    // optional DLLs). One DLL per call (rotating) to keep I/O/CPU negligible.
    //--------------------------------------------------------------------------
    static unsigned long Crc32OfFile(const char* path)
    {
        HANDLE hf = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
        if (hf == INVALID_HANDLE_VALUE) return 0;

        unsigned long size = GetFileSize(hf, 0);
        if (size == 0xFFFFFFFF || size == 0 || size > 0x4000000) // cap 64MB
        { CloseHandle(hf); return 0; }

        unsigned char* buf = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, size);
        if (!buf) { CloseHandle(hf); return 0; }

        unsigned long crc = 0;
        DWORD got = 0;
        if (ReadFile(hf, buf, size, &got, 0) && got == size)
            crc = Crc32Calc(buf, size);   // 0 means "unreadable" - treated as mismatch

        HeapFree(GetProcessHeap(), 0, buf);
        CloseHandle(hf);
        return crc;
    }

    int CheckModIntegrity()
    {
#if UFCFG_MOD_INTEGRITY
        static int s_modIdx = 0;

        if (s_modHashes[0].name == 0) return UF_OK;   // table empty -> no-op

        // pick the next listed DLL (rotate, skipping the sentinel)
        const UFModHash* e = &s_modHashes[s_modIdx];
        if (e->name == 0) { s_modIdx = 0; e = &s_modHashes[0]; }
        ++s_modIdx;

        // only verify a DLL that is actually loaded right now
        HMODULE hMod = GetModuleHandleA(e->name);
        if (!hMod) return UF_OK;

        char path[MAX_PATH];
        if (!GetModuleFileNameA(hMod, path, MAX_PATH)) return UF_OK;

        unsigned long crc = Crc32OfFile(path);
        if (crc != e->crc)
            return UF_DLL_TAMPER;
#endif
        return UF_OK;
    }
}
