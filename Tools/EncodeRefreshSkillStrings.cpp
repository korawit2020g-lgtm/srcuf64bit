// Encode an already authenticated name table with the Refresh editor's native
// CRijndael format. Inputs are never modified; output must not exist.
#include "stdafx.h"
#include "../Lib_Engine/Common/Rijndael.h"
#include "../Lib_Engine/Common/StringFile.h"
#include <cstdio>
#include <stdexcept>
#include <vector>
namespace CDebugSet {
    void ToLogFile(const char*,...) { fprintf(stderr,"native stream diagnostic\n"); }
    void MsgBox(const char*,...) { throw std::runtime_error("native stream error"); }
}
int main(int argc,char** argv)
{
    if(argc!=3)return 2;
    try {
        FILE* input=fopen(argv[1],"rb");
        if(!input)throw std::runtime_error("input open failed");
        fseek(input,0,SEEK_END);long length=ftell(input);rewind(input);
        if(length<=0 || length>1024*1024){fclose(input);throw std::runtime_error("input size invalid");}
        std::vector<char> plain(length);
        size_t read=fread(&plain[0],1,length,input);fclose(input);
        if(read!=size_t(length))throw std::runtime_error("input read failed");
        for(long i=0;i<length;++i)if(!plain[i])throw std::runtime_error("embedded NUL in table");
        const int version=CRijndael::VERSION;
        CRijndael cipher;
        cipher.Initialize(version,CRijndael::sm_Version[version-1].c_str(),
                          CRijndael::sm_KeyLength[version-1],CRijndael::sm_chain0,
                          CRijndael::sm_KeyLength[version-1]);
        int encodedLength=cipher.GetEncryptLength(int(length));
        std::vector<char> encoded(encodedLength),decoded(encodedLength);
        cipher.EncryptEx(&plain[0],&encoded[0],int(length));
        cipher.DecryptEx(&encoded[0],&decoded[0],encodedLength);
        if(memcmp(&plain[0],&decoded[0],length))throw std::runtime_error("native roundtrip failed");
        for(int i=int(length);i<encodedLength;++i)if(decoded[i])throw std::runtime_error("padding mismatch");
        HANDLE output=CreateFileA(argv[2],GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(output==INVALID_HANDLE_VALUE)throw std::runtime_error("output exists or cannot be created");
        DWORD written=0;
        BOOL ok=WriteFile(output,&version,sizeof(version),&written,NULL);
        ok=ok && written==sizeof(version);
        if(ok)ok=WriteFile(output,&encoded[0],encodedLength,&written,NULL) && written==DWORD(encodedLength);
        CloseHandle(output);
        if(!ok)throw std::runtime_error("output write failed");
        // Same stream and default buffer size used by the Refresh name loader.
        CStringFile before,after;
        if(!before.Open(argv[1],FALSE) || !after.Open(argv[2],TRUE))throw std::runtime_error("native reopen failed");
        CString a,b;unsigned lines=0,paddingLines=0;
        while(true){DWORD x=before.GetNextLine(a),y=after.GetNextLine(b);
            // CStringFile exposes a final empty line for zero cipher padding.
            // GLStringTable skips it; compare all actual input lines exactly.
            if(!x && y && b.IsEmpty()){
                if(++paddingLines>2)throw std::runtime_error("unexpected padding lines");
                continue;
            }
            if(bool(x)!=bool(y) || a!=b){
                fprintf(stderr,"line comparison mismatch after=%u source-line=%lu encoded-line=%lu source-length=%d encoded-length=%d\n",lines,x,y,a.GetLength(),b.GetLength());
                throw std::runtime_error("native line comparison failed");}
            if(!x)break;if(++lines>30000)throw std::runtime_error("line budget exceeded");}
        printf("PASS_NATIVE_STRING_CONVERSION version=%d bytes=%ld lines=%u exact-content-lines=1 padding-lines=%u\n",version,length,lines,paddingLines);
        return 0;
    }catch(const std::exception& e){fprintf(stderr,"CONVERSION_FAILED: %s\n",e.what());return 10;}
}
