/*ufdev safe*/
//==============================================================================
//  ufcrcgen - generate known-good CRC32 lines for UFSafe/UFModList.h
//
//  Computes the SAME CRC32 that UF Safe uses at runtime (zlib/standard,
//  polynomial 0xEDB88320, init 0xFFFFFFFF, final XOR 0xFFFFFFFF) over each file
//  and prints a paste-ready line per file.
//
//  Build (any compiler, no dependencies), e.g. with VS2003:
//      cl /nologo ufcrcgen.cpp
//  or g++:
//      g++ -O2 -o ufcrcgen ufcrcgen.cpp
//
//  Use (run on the REAL DLLs that ship / load with the game):
//      ufcrcgen Lib_Engine.dll EGameEncrypt.dll MyRossoEncrypt.dll ...
//  Then paste the printed lines between the "ufcrcgen begin/end" markers in
//  GameClient2/UFSafe/UFModList.h, and rebuild MiniA.exe.
//
//  IMPORTANT: re-run this and update UFModList.h every time you rebuild/patch a
//  listed DLL, or it will false-positive.
//==============================================================================
#include <stdio.h>
#include <stdlib.h>

static unsigned long g_tab[256];

static void crc_init()
{
    for (unsigned long i = 0; i < 256; ++i)
    {
        unsigned long c = i;
        for (int k = 0; k < 8; ++k)
            c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
        g_tab[i] = c;
    }
}

static unsigned long crc32_buf(const unsigned char* p, unsigned long n)
{
    unsigned long c = 0xFFFFFFFFUL;
    for (unsigned long i = 0; i < n; ++i)
        c = g_tab[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFUL;
}

static const char* base_name(const char* p)
{
    const char* s = p;
    for (const char* q = p; *q; ++q)
        if (*q == '\\' || *q == '/') s = q + 1;
    return s;
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        fprintf(stderr,
            "usage: ufcrcgen <file.dll> [more.dll ...]\n"
            "  Paste the printed lines into GameClient2/UFSafe/UFModList.h\n");
        return 1;
    }

    crc_init();

    for (int a = 1; a < argc; ++a)
    {
        FILE* f = fopen(argv[a], "rb");
        if (!f) { fprintf(stderr, "// SKIP (cannot open): %s\n", argv[a]); continue; }

        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz <= 0) { fclose(f); fprintf(stderr, "// SKIP (empty): %s\n", argv[a]); continue; }

        unsigned char* buf = (unsigned char*)malloc((size_t)sz);
        if (!buf) { fclose(f); fprintf(stderr, "// SKIP (no mem): %s\n", argv[a]); continue; }

        long got = (long)fread(buf, 1, (size_t)sz, f);
        fclose(f);
        if (got != sz) { free(buf); fprintf(stderr, "// SKIP (read fail): %s\n", argv[a]); continue; }

        unsigned long c = crc32_buf(buf, (unsigned long)sz);
        free(buf);

        printf("    { \"%s\", 0x%08lx },\n", base_name(argv[a]), c);
    }

    return 0;
}
