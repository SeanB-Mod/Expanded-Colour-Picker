#include "common.h"
#include "colour.h"
#include <vector>
#include <cstring>
#include <cstddef>
#include <cassert>
#include <cstdio>
using C=colour::RGBA;
#include "palette_store.h"
struct List{std::vector<C> colors;};
static List combined,initial;
static void *paletteList=&combined,*paletteNative=&initial,*paletteMeta=(void*)1,*status=nullptr;
static PaletteScope paletteScope{1,0,9,123},liveScope=paletteScope;
static PaletteSnapshot paletteSaved{},palettePending{};
static bool paletteHaveSaved=false,paletteSavePending=false,failed=false;
static int countBox,failAt=-1,marked=0,commits=0;
static void* currentMeta=(void*)1;
static void* published=&initial;
static bool rejectPublish=false;
static void* ref(void*,const char*){return published;}
static std::vector<List*> allocations;
static void* cls(void* o){return o;}
static bool paletteScopeNow(PaletteScope& s){s=liveScope;return true;}
static void* metagame(){return currentMeta;}
static void log(const char*){}
static void text(void*,const char*){}
static int integer(void* p){return *(int*)p;}
template<class T>static T unboxValue(void* p){return *(T*)p;}
static void* call(void* p,const char* n,int=0,void** a=nullptr){
 auto list=(List*)p;
 if(!strcmp(n,"get_Count")){countBox=(int)list->colors.size();return &countBox;}
 if(!strcmp(n,"get_Item"))return &list->colors.at(*(int*)a[0]);
 if(!strcmp(n,".ctor")){list->colors.clear();return nullptr;}
 if(!strcmp(n,"Add")){if((int)list->colors.size()==failAt){failed=true;return nullptr;}list->colors.push_back(*(C*)a[0]);return nullptr;}
 assert(false);return nullptr;
}
static const void* field(void*,const char* n){return !strcmp(n,"SwatchColors")?(void*)1:(void*)2;}
struct Api{
 static void* object_new(void*){auto p=new List;allocations.push_back(p);return p;}
 static uintptr_t gchandle_new(void*,bool){return 1;}
 static void gchandle_free(uintptr_t){}
 static void field_set_value(void*,const void* f,void* p){assert(f!=(void*)1);assert(*(bool*)p);++marked;}
 static void field_set_value_object(void*,const void* f,void* object){assert(f==(void*)1);bool known=object==&initial;for(auto p:allocations)known=known||p==object;assert(known);if(!rejectPublish)published=object;}
};static Api api;
static bool paletteFlush(){paletteSaved=palettePending;paletteHaveSaved=true;paletteSavePending=false;++commits;return true;}
static bool publishPalette(void* replacement){
    auto f=field(cls(paletteMeta),"SwatchColors");auto previous=ref(paletteMeta,"SwatchColors");
    // References use the explicit object setter, not a pointer to a local variable.
    api.field_set_value_object(paletteMeta,f,replacement);
    if(ref(paletteMeta,"SwatchColors")==replacement)return true;
    api.field_set_value_object(paletteMeta,f,previous);
    log("PALETTE: reference write failed readback; original restored.\r\n");failed=true;return false;
}
static void palettePersist(){
    PaletteScope now{};if(!paletteScopeNow(now)||!sameScope(now,paletteScope)||metagame()!=paletteMeta){log("PALETTE SAVE: context changed; refusing stale palette write.\r\n");failed=true;return;}
    int count=integer(call(paletteList,"get_Count"));
    // Only ten swatches are exposed to retail/Aquarium. Extra slots remain owned
    // by this mod, so removing Colour Picker restores working stock controls.
    auto replacement=api.object_new(cls(paletteNative));auto handle=api.gchandle_new(replacement,false);call(replacement,".ctor");
    for(int i=0;i<count&&i<10&&!failed;++i){void* a[]={&i};C c=unboxValue<C>(call(paletteList,"get_Item",1,a));void* b[]={&c};call(replacement,"Add",1,b);}
    if(failed){api.gchandle_free(handle);return;}
    if(!publishPalette(replacement)){api.gchandle_free(handle);return;}paletteNative=replacement;api.gchandle_free(handle);
    bool yes=true;auto dirty=field(cls(paletteMeta),"_hasUnsavedChangesLowImportance");api.field_set_value(paletteMeta,dirty,&yes);
    std::vector<C> extra;for(int i=10;i<count&&i<35;++i){void* a[]={&i};extra.push_back(unboxValue<C>(call(paletteList,"get_Item",1,a)));}
    auto next=paletteEncode(paletteScope,extra);
    if(!paletteHaveSaved||memcmp(&next,&paletteSaved,sizeof(next))){palettePending=next;paletteSavePending=true;if(!paletteFlush())text(status,"Extra swatches not saved");}
}

int main(){
 (void)&paletteReadFile;(void)&paletteWriteFile;
 // The real adapter must publish at most ten entries for every full palette size.
 for(int n=0;n<=35;++n){
  combined.colors.clear();for(int i=0;i<n;++i)combined.colors.push_back({i/35.f,.2f,.3f,1});
  palettePersist();assert(!failed);auto native=(List*)paletteNative;
  assert(native->colors.size()==(size_t)(n<10?n:10));assert(paletteSaved.count==(unsigned)(n>10?n-10:0));
  assert(paletteDecode(paletteSaved,paletteScope));
  for(int i=0;i<n&&i<10;++i)assert(!memcmp(&native->colors[i],&combined.colors[i],sizeof(C)));
  for(int i=10;i<n;++i)assert(!memcmp(&paletteSaved.extra[i-10],&combined.colors[i],sizeof(C)));
 }
 assert(published==paletteNative);
 rejectPublish=true;void* oldNative=paletteNative;palettePersist();assert(failed&&paletteNative==oldNative&&published==oldNative);rejectPublish=false;failed=false;
 int oldCommits=commits;palettePersist();assert(commits==oldCommits); // no redundant disk write for identical extras
 void* before=paletteNative;int oldMarks=marked;failAt=4;palettePersist();assert(failed&&paletteNative==before&&marked==oldMarks);
 failed=false;failAt=-1;liveScope.career++;palettePersist();assert(failed&&paletteNative==before&&marked==oldMarks);
 for(auto p:allocations)delete p;
 puts("PASS: actual persistence adapter splits 0..35 into <=10 native and <=25 extras; skips unchanged extra writes; failed prefix construction and changed career preserve native palette.");
}
