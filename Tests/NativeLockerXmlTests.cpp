#include "D:/srcuf64bit/Lib_Engine/GUInterface/tinyxml.h"
#include <stdexcept>
#include <cstring>

static TiXmlElement* Control(TiXmlDocument& doc,const char* id) {
    TiXmlElement* root=doc.FirstChildElement("INTERFACE");
    if(!root) throw std::runtime_error("INTERFACE root missing");
    for(TiXmlElement* node=root->FirstChildElement("CONTROL");node;node=node->NextSiblingElement("CONTROL")) {
        const char* candidate=node->Attribute("Id");
        if(candidate && std::strcmp(candidate,id)==0) return node->FirstChildElement("WINDOW_POS");
    }
    throw std::runtime_error("storage control missing");
}
static int Value(TiXmlDocument& doc,const char* id,const char* attr) {
    TiXmlElement* node=Control(doc,id);
    int result=0;
    if(!node || node->QueryIntAttribute(attr,&result)!=TIXML_SUCCESS) throw std::runtime_error("storage coordinate missing");
    return result;
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) return 2;
        TiXmlDocument doc;
        if(!doc.LoadFile(argv[1])) {
            std::printf("FAIL: native encrypted GUI XML load: %s\n",doc.ErrorDesc());
            return 1;
        }
        if(Value(doc,"STORAGE_WINDOW","H")!=284 || Value(doc,"STORAGE_PAGE","H")!=215 || Value(doc,"STORAGE_MONEY_BACK","Y")!=261)
            throw std::runtime_error("wrong six-row layout");
        for(int row=0;row<6;++row) {
            char name[64]; std::sprintf(name,"STORAGE_ITEM_SLOT%d",row);
            if(Value(doc,name,"Y")!=row*36 || Value(doc,name,"W")!=215 || Value(doc,name,"H")!=35)
                throw std::runtime_error("wrong row coordinates");
        }
        if(Value(doc,"STORAGE_MONEY_BUTTON_F","Y")!=0) throw std::runtime_error("flip local offset changed");
        std::printf("PASS: encrypted GUI XML loads through production TinyXML sources + CCrypt decrypt body; 6x6 geometry and flip offset verified\n");
        return 0;
    } catch(const std::exception& error) {
        std::printf("FAIL: %s\n",error.what());
        return 1;
    }
}
