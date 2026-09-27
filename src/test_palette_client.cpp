#include <cassert>
#include <cstring>
#include <cstdio>
static void* menu=(void*)1;static bool installed=false,exported=false;static int result=1,calls=0;
static int provider(void* m,unsigned op){assert(m==menu&&op<=2);++calls;return result;}
static void* GetModuleHandleW(const wchar_t*){return installed?(void*)1:nullptr;}
static void* GetProcAddress(void*,const char* name){assert(!strcmp(name,"TPM_Aquarium_PaletteBridgeV1"));return exported?(void*)&provider:nullptr;}
using AquariumPaletteBridge=int(__cdecl*)(void*,unsigned);
static bool paletteAquariumOwner=false,paletteAquariumClaimed=false;
static int aquariumPalette(unsigned operation){
    auto mod=GetModuleHandleW(L"TPM-AquaColour.dll");
    auto bridge=mod?reinterpret_cast<AquariumPaletteBridge>(GetProcAddress(mod,"TPM_Aquarium_PaletteBridgeV1")):nullptr;
    return bridge?bridge(menu,operation):0;
}


int main(){
 assert(!paletteAquariumOwner&&!paletteAquariumClaimed);
 assert(aquariumPalette(0)==0&&calls==0);installed=true;
 assert(aquariumPalette(0)==0&&calls==0);exported=true;
 assert(aquariumPalette(0)==1&&aquariumPalette(1)==1&&aquariumPalette(2)==1&&calls==3);
 result=-1;assert(aquariumPalette(1)==-1);result=0;assert(aquariumPalette(0)==0);
 puts("PASS: absent Aquarium, older Aquarium without palette export, late availability, query/acquire/release, unsafe and unowned results.");
}
