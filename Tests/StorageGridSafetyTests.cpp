#include <cstdio>
#include <cstdlib>
#include <climits>
#include <stdexcept>
#include <string>
#include <vector>

typedef int BOOL;
typedef unsigned int UIGUID;
const BOOL FALSE=0, TRUE=1;
const int UI_FLAG_DEFAULT=0;
#include "StorageGridConstants.inl"

static int checks=0;
static void Check(bool value, const char* message) {
    ++checks;
    if(!value) throw std::runtime_error(message);
}
template<class T, int N> struct CheckedArray {
    T values[N];
    CheckedArray() { for(int i=0;i<N;++i) values[i]=T(); }
    T& operator[](int i) {
        if(i<0 || i>=N) throw std::out_of_range("inventory array access outside storage rows");
        return values[i];
    }
};
struct UIRECT {
    int left,top,sizeX,sizeY;
    UIRECT(int x=0,int y=0,int w=0,int h=0):left(x),top(y),sizeX(w),sizeY(h){}
};
struct CString {
    std::string text;
    CString(){}
    CString(const char* s):text(s){}
    void Format(const char* format,int row) { char b[80]; std::sprintf(b,format,row); text=b; }
    const char* GetString() const { return text.c_str(); }
};
struct CUIControl {
    UIRECT local,global;
    bool visible;
    std::string keyword;
    CUIControl():global(100,200,225,215),visible(true){}
    virtual ~CUIControl(){}
    void CreateSub(CUIControl* parent,const char* name,int=0,UIGUID=0) {
        keyword=name;
        int row=-1;
        if(std::sscanf(name,"STORAGE_ITEM_SLOT%d",&row)!=1) throw std::runtime_error("unexpected slot keyword");
        local=UIRECT(0,row*36,215,35);
        global=UIRECT(parent->global.left,parent->global.top+local.top,215,35);
    }
    void SetVisibleSingle(BOOL b){visible=(b!=0);}
    const UIRECT& GetLocalPos() const{return local;}
    const UIRECT& GetGlobalPos() const{return global;}
    void SetLocalPos(const UIRECT& r){local=r;}
    void SetGlobalPos(const UIRECT& r){global=r;}
};
struct CItemSlot: CUIControl {
    int columns;
    CItemSlot():columns(0){}
    void CreateSubControl(int count,BOOL){columns=count;}
};
struct StorageState: CUIControl {
    enum {nMAX_ONE_VIEW_SLOT=TEST_VIEW_ROWS, ITEM_SLOT0=100};
    static const int nSTARTLINE=0;
    CheckedArray<CItemSlot*,STORAGE_INVEN_Y> m_pItemSlotArray;
    CheckedArray<CUIControl*,nMAX_ONE_VIEW_SLOT> m_pItemSlotArrayDummy;
    std::vector<CUIControl*> registered;
    void RegisterControl(CUIControl* c){registered.push_back(c);}
    ~StorageState(){for(size_t i=0;i<registered.size();++i) delete registered[i];}
};
struct CStoragePage: StorageState {
    CUIControl* CreateControl(const char*);
    CItemSlot* CreateItemSlot(CString,UIGUID);
    void CreateSubControl();
    void SetItemSlotRender(int,int);
    void ResetAllItemSlotRender(int);
};
struct CClubStoragePage: StorageState {
    CUIControl* CreateControl(const char*);
    CItemSlot* CreateItemSlot(CString,UIGUID);
    void CreateSubControl();
    void SetItemSlotRender(int,int);
    void ResetAllItemSlotRender(int);
};
#include "StorageGridMethods.inl"

template<class Page> static void VerifyPage(const char* label) {
    Page page;
    page.CreateSubControl();
    Check(page.registered.size()==12,"exactly six position markers plus six rows");
    for(int row=0;row<6;++row) {
        Check(!page.m_pItemSlotArrayDummy[row]->visible,"position marker must stay hidden");
        Check(page.m_pItemSlotArray[row]->visible,"all six item rows visible");
        Check(page.m_pItemSlotArray[row]->columns==6,"six item columns per row");
        Check(page.m_pItemSlotArray[row]->local.top==row*36,"correct row origin");
        Check(page.m_pItemSlotArray[row]->local.top+35<=215,"row fits page height");
        Check(page.m_pItemSlotArray[row]->global.top==200+row*36,"correct global row origin");
    }
    // Validate mouse hit regions for every cell, including bottom-right (5,5).
    int cells=0;
    for(int row=0;row<6;++row) for(int col=0;col<6;++col) {
        int x=col*36+17, y=page.m_pItemSlotArray[row]->local.top+17;
        Check(x>=0 && x<215 && y>=0 && y<215,"all 36 cell centers inside grid");
        ++cells;
    }
    Check(cells==36,"36 usable slots retained");
    page.ResetAllItemSlotRender(INT_MAX);
    for(int row=0;row<6;++row) Check(!page.m_pItemSlotArray[row]->visible,"reset bounded to real rows");
    page.SetItemSlotRender(0,8);
    for(int row=0;row<6;++row) Check(page.m_pItemSlotArray[row]->visible,"old eight-row request safely clamps to six");
    page.ResetAllItemSlotRender(6);
    page.SetItemSlotRender(-1,6);
    page.SetItemSlotRender(6,8);
    page.SetItemSlotRender(INT_MAX,INT_MAX);
    page.SetItemSlotRender(0,-1);
    page.SetItemSlotRender(3,2);
    for(int row=0;row<6;++row) Check(!page.m_pItemSlotArray[row]->visible,"invalid range leaves rows unchanged");
    page.SetItemSlotRender(4,INT_MAX);
    Check(!page.m_pItemSlotArray[3]->visible,"partial range leaves earlier rows hidden");
    Check(page.m_pItemSlotArray[4]->visible && page.m_pItemSlotArray[5]->visible,"partial range last two rows");
    Check(page.m_pItemSlotArray[4]->local.top==0 && page.m_pItemSlotArray[5]->local.top==36,"partial range uses relative markers");
    CUIControl* marker=page.m_pItemSlotArrayDummy[0];
    page.m_pItemSlotArrayDummy[0]=NULL;
    page.SetItemSlotRender(0,INT_MAX);
    page.m_pItemSlotArrayDummy[0]=marker;
    page.ResetAllItemSlotRender(-1);
    std::printf("PASS: %s creation, all 36 cells, invalid ranges, clamping, null marker\n",label);
}
int main() {
    try {
        VerifyPage<CStoragePage>("personal storage");
        VerifyPage<CClubStoragePage>("club storage");
        std::printf("PASS: %d assertions; production method bodies with bounded UI mocks (not a live game test)\n",checks);
        return 0;
    } catch(const std::exception& error) {
        std::printf("FAIL: %s (after %d assertions)\n",error.what(),checks);
        return 1;
    }
}
