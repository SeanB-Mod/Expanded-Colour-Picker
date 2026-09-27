#include "colour.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
using C=colour::RGBA;
static constexpr int paletteCapacity=35;
static std::vector<C> storage;
static void *paletteList=&storage,*menu=(void*)3;
static int paletteSelected=-1,dirtyCount=0,retailIndex=8,owner=0,retailCalls=0,bridgeCalls=0;
static bool paletteReady=true,failed=false;
static C current{.1f,.2f,.3f,1},paletteObserved=current;
static int boxedInt;
static int integer(void* p){return *(int*)p;}
static void* cls(void* p){return p;}
static const void* field(void*,const char* n){return !strcmp(n,"_swatchIndex")?(void*)1:(void*)2;}
struct Api{static void field_set_value(void*,const void* f,void* p){if(f==(void*)1)retailIndex=*(int*)p;else if(*(bool*)p)++dirtyCount;}};static Api api;
static void log(const char*){}
template<class T> static T unboxValue(void* p){assert(p);return *(T*)p;}
static void* call(void* list,const char* name,int n=0,void** a=nullptr){
 assert(list==&storage);(void)n;
 if(!strcmp(name,"get_Count")){boxedInt=(int)storage.size();return &boxedInt;}
 if(!strcmp(name,"get_Item")){int i=*(int*)a[0];assert(i>=0&&i<(int)storage.size());return &storage[i];}
 if(!strcmp(name,"set_Item")){int i=*(int*)a[0];assert(i>=0&&i<(int)storage.size());storage[i]=*(C*)a[1];return nullptr;}
 if(!strcmp(name,"Add")){storage.push_back(*(C*)a[0]);return nullptr;}
 if(!strcmp(name,"RemoveAt")){int i=*(int*)a[0];assert(i>=0&&i<(int)storage.size());storage.erase(storage.begin()+i);return nullptr;}
 assert(false);return nullptr;
}
static bool sameColour(C a,C b){return colour::byte(a.r)==colour::byte(b.r)&&colour::byte(a.g)==colour::byte(b.g)&&colour::byte(a.b)==colour::byte(b.b);}
static C currentColour(){return current;}
static int aquariumColour(unsigned op,C& c){assert(op==1);++bridgeCalls;if(owner==1)current=c;return owner;}
static void applyStockColour(C c){++retailCalls;assert(retailIndex==-1);current=c;}
static void sync(C){}
static void palettePersist(){++dirtyCount;}
static int paletteCount(){return paletteList?integer(call(paletteList,"get_Count")):-1;}
static C paletteColour(int index){void* a[]={&index};return unboxValue<C>(call(paletteList,"get_Item",1,a));}
static void paletteDirty(){palettePersist();}
static void clearRetailSelection(){int none=-1;auto f=field(cls(menu),"_swatchIndex");if(f)api.field_set_value(menu,f,&none);}
static void paletteObserve(){
    if(!paletteReady||failed)return;
    C now=currentColour();
    if(!sameColour(now,paletteObserved)&&paletteSelected>=0&&paletteSelected<paletteCount()){
        C opaque=now;opaque.a=1;void* a[]={&paletteSelected,&opaque};call(paletteList,"set_Item",2,a);if(!failed)paletteDirty();
    }
    paletteObserved=now;
}
static void paletteAppend(){
    int count=paletteCount();if(count<0||count>=paletteCapacity)return;
    C c=currentColour();c.a=1;void* a[]={&c};call(paletteList,"Add",1,a);
    if(!failed&&paletteCount()==count+1){paletteSelected=count;paletteObserved=c;paletteDirty();log("PALETTE: added shared swatch.\r\n");}
}
static void palettePick(int index){
    if(index<0||index>=paletteCount()||index>=paletteCapacity)return;
    C c=paletteColour(index);clearRetailSelection();int owner=aquariumColour(1,c);
    if(owner<0){log("PALETTE: aquarium rejected swatch; no retail callback used.\r\n");return;}
    if(owner==0)applyStockColour(c);
    if(!failed){paletteSelected=index;paletteObserved=currentColour();sync(paletteObserved);}
}
static void paletteRemove(){
    if(paletteSelected<0||paletteSelected>=paletteCount())return;
    void* a[]={&paletteSelected};call(paletteList,"RemoveAt",1,a);paletteSelected=-1;if(!failed)paletteDirty();
}

int main(){
 for(int i=0;i<10;++i)storage.push_back(C{i/35.f,.1f,.2f,1});
 auto original=storage;
 for(int i=10;i<35;++i){current={i/35.f,.6f,.7f,1};paletteAppend();assert(paletteCount()==i+1&&paletteSelected==i);}
 assert(dirtyCount==25);paletteAppend();assert(paletteCount()==35&&dirtyCount==25);
 for(int i=0;i<10;++i)assert(sameColour(storage[i],original[i]));
 palettePick(34);assert(paletteSelected==34&&retailCalls==1&&retailIndex==-1);
 current={.9f,.8f,.2f,1};paletteObserve();assert(sameColour(storage[34],current)&&dirtyCount==26);
 paletteObserve();assert(dirtyCount==26);
 int calls=retailCalls;owner=1;palettePick(33);assert(paletteSelected==33&&retailCalls==calls&&sameColour(current,storage[33]));
 current={.12f,.34f,.99f,1};paletteObserve();assert(sameColour(storage[33],current));
 owner=-1;C before=current;int selected=paletteSelected;palettePick(32);assert(paletteSelected==selected&&sameColour(current,before)&&retailCalls==calls);
 paletteSelected=34;paletteRemove();assert(paletteCount()==34&&paletteSelected==-1&&sameColour(current,before));
 paletteAppend();assert(paletteCount()==35&&paletteSelected==34);
 paletteSelected=0;C next=storage[1];paletteRemove();assert(paletteCount()==34&&sameColour(storage[0],next));
 paletteSelected=-1;int size=paletteCount(),dirty=dirtyCount;paletteRemove();assert(paletteCount()==size&&dirtyCount==dirty);
 paletteSelected=99;paletteRemove();assert(paletteCount()==size);
 palettePick(-1);palettePick(35);assert(retailCalls==calls);
 storage.clear();paletteSelected=-1;paletteAppend();assert(paletteCount()==1&&paletteSelected==0);
 paletteRemove();assert(paletteCount()==0&&paletteSelected==-1);
 // Existing oversized saves are never trimmed implicitly.
 for(int i=0;i<40;++i)storage.push_back(current);
 dirty=dirtyCount;paletteAppend();assert(paletteCount()==40&&dirtyCount==dirty);
 paletteSelected=-1;current={.5f,.5f,.5f,1};paletteObserve();assert(dirtyCount==dirty);
 puts("PASS: preserves original 10; adds through 35/refuses 36; selects and edits slots 34/35; aquarium bridge routing/rejection; deletion/refill/empty and oversized palettes.");
}
