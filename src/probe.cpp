#include "common.h"
#include <vector>
#include "colour.h"
#include "lifecycle.h"
static HMODULE self;
static DWORD WINAPI start(void*) { lifecycle::run(self); return 0; }
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,void*) {
    if(reason==DLL_PROCESS_ATTACH) {
        self=instance;
        HANDLE worker=CreateThread(nullptr,0,start,nullptr,0,nullptr);
        if(!worker)return FALSE;
        CloseHandle(worker);
    }
    return TRUE;
}
