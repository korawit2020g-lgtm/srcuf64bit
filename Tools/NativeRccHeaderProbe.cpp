// Read-only fixed-header compatibility probe. Never invokes GLMapList::LOAD.
#include "../Lib_Engine/stdafx.h"
#include "../Lib_Engine/Common/SerialMemory.h"
#include "../Lib_Engine/Common/Unzipper.h"
#include "../Lib_Engine/Crypt.h"

class HeaderProbe : public CSerialMemory
{
public:
    bool Header(char (&label)[FILETYPESIZE+1],DWORD& version,UINT& bytes)
    {
        memset(label,0,sizeof(label));version=0;bytes=m_nBufSize;
        if (!m_pBuffer || m_nBufSize<FILETYPESIZE+sizeof(DWORD)) return false;
        memcpy(label,m_pBuffer,FILETYPESIZE);
        memcpy(&version,m_pBuffer+FILETYPESIZE,sizeof(version));
        return memchr(m_pBuffer,0,FILETYPESIZE)!=NULL;
    }
};

int main(int argc,char** argv)
{
    if (argc!=2) { printf("usage: NativeRccHeaderProbe <glogic.rcc>\n");return 2; }
    if (!AfxWinInit(GetModuleHandle(NULL),NULL,GetCommandLine(),0))
    { printf("FAIL_MFC_INIT\n");return 3; }
    printf("Compiled native archive reader: pointer-bytes=%u RCC-enabled=%d header-size=%u\n",
        unsigned(sizeof(void*)),int(CCrypt::bCryptRCC),unsigned(FILETYPESIZE+sizeof(DWORD)));
    if (!CCrypt::bCryptRCC) { printf("FAIL_RCC_DISABLED\n");return 4; }
    if (!CUnzipper::LOADFILE_RCC(argv[1])) { printf("FAIL_ZIP_INDEX\n");return 5; }
    HeaderProbe stream;
    if (!stream.OpenFile(argv[1],"mapslist.mst",EMBYTECRYPT_NONE,FALSE))
    { printf("FAIL_NATIVE_OPEN\n");return 6; }
    char header[FILETYPESIZE+1]={0};DWORD version=0;UINT bytes=0;
    const bool terminated=stream.Header(header,version,bytes);
    const bool matched=terminated && !strcmp(header,"GLMAPS_LIST");
    printf("Fixed header: uncompressed-bytes=%u nul-in-128=%d GLMAPS_LIST=%d version=0x%08lX first8=",
        bytes,int(terminated),int(matched),version);
    for(unsigned index=0;index<8;++index)printf("%02X",unsigned((BYTE)header[index]));
    printf("\n");
    if (!matched || version!=0x0401)
    { printf("FAIL_COMPILED_RCC_HEADER_MISMATCH_NO_ROWS_PARSED\n");return 7; }
    char nativeLabel[FILETYPESIZE+1]={0};DWORD nativeVersion=0;
    // GetFileType is called only after independently proving the native
    // source array contains a terminating NUL inside its fixed 128 bytes.
    stream.GetFileType(nativeLabel,sizeof(nativeLabel),nativeVersion);
    if (strcmp(nativeLabel,"GLMAPS_LIST") || nativeVersion!=0x0401)
    { printf("FAIL_NATIVE_GETFILETYPE\n");return 8; }
    printf("PASS_COMPILED_NATIVE_RCC_MAPSLIST_HEADER_ONLY_NO_ROWS_PARSED\n");
    return 0;
}
