#include <cassert>
#include <cstdio>
#include <cstring>
struct C{float r,g,b,a;};using HMODULE=void*;
static void* menu=(void*)1;static bool installed=false,supported=false,enabled=true;static int result=0,calls=0;
static int provider(void*,unsigned,float* c){++calls;if(result==1){c[0]=.2f;c[1]=.4f;c[2]=.6f;c[3]=1;}return result;}
static HMODULE GetModuleHandleW(const wchar_t*){return installed?(void*)1:nullptr;}
static void* GetProcAddress(void*,const char*){return supported?(void*)&provider:nullptr;}
static void* ref(void*,const char*){return (void*)2;}static void* call(void*,const char*){return enabled?(void*)1:nullptr;}static bool boolean(void* p){return p!=nullptr;}
// Resolve lazily: Aquarium is optional and can load after ColourPicker.
using AquariumBridge=int(__cdecl*)(void*,unsigned,float*);
static int aquariumColour(unsigned op,C& color){
    HMODULE mod=GetModuleHandleW(L"TPM-AquaColour.dll");
    auto bridge=mod?reinterpret_cast<AquariumBridge>(GetProcAddress(mod,"TPM_Aquarium_ColourBridgeV1")):nullptr;
    float rgba[]={color.r,color.g,color.b,color.a};
    int result=bridge?bridge(menu,op,rgba):0;
    if(result==1){color={rgba[0],rgba[1],rgba[2],rgba[3]};return 1;}
    if(result!=0)return -1;
    // Old aquarium builds disable the borrowed stock widget. Never run stock item callbacks there.
    auto widget=ref(menu,"_widgetColorPicker");
    if(mod&&widget&&!boolean(call(widget,"get_enabled")))return -1;
    return 0;
}

int main(){C c{};assert(aquariumColour(1,c)==0&&calls==0);
 installed=true;enabled=false;assert(aquariumColour(1,c)==-1&&calls==0);
 supported=true;result=1;assert(aquariumColour(0,c)==1&&c.b==.6f);assert(aquariumColour(1,c)==1);
 result=-1;assert(aquariumColour(1,c)==-1);
 result=0;assert(aquariumColour(1,c)==-1);enabled=true;assert(aquariumColour(1,c)==0);
 puts("PASS: no aquarium, old disabled aquarium, supported read/write, rejection never stock-fallback, normal item picker");}
