#ifndef UF_EXE_CRC_H
#define UF_EXE_CRC_H

// CRC32 of MiniA.exe (zlib/standard, poly 0xEDB88320) - same as UFSafe ufcrcgen.
unsigned long UF_FileCRC32(const char* path);
unsigned long UF_GetRunningExeCRC();

// expected == 0 -> check disabled.  Returns 0 if OK, non-zero if rejected.
int UF_CheckClientExeCRC(unsigned long dwClientCRC, unsigned long dwExpected);

#endif
