#pragma once
#include <atomic>
#include "il2cpp_array_layout.h"
#include <map>
#include <cstdio>
#include <cstring>

namespace lifecycle {
static HWND window=nullptr;
static DWORD windowThread=0;
static UINT message=0;
static std::atomic<bool> stopping{false};
static HANDLE logFile=INVALID_HANDLE_VALUE;
static SRWLOCK logLock=SRWLOCK_INIT;
static void log(const char* text) {
    AcquireSRWLockExclusive(&logLock);
    if(logFile!=INVALID_HANDLE_VALUE){DWORD n=0;WriteFile(logFile,text,static_cast<DWORD>(strlen(text)),&n,nullptr);FlushFileBuffers(logFile);}
    ReleaseSRWLockExclusive(&logLock);
}
struct Api {
    void* (*domain_get)();
    void* (*thread_current)();
    const void** (*domain_get_assemblies)(void*,size_t*);
    const void* (*assembly_get_image)(const void*);
    void* (*class_from_name)(const void*,const char*,const char*);
    void* (*class_get_parent)(void*);
    const void* (*class_get_method_from_name)(void*,const char*,int);
    const void* (*class_get_field_from_name)(void*,const char*);
    void* (*object_get_class)(void*);
    void* (*runtime_invoke)(const void*,void*,void**,void**);
    const void* (*class_get_type)(void*);
    void* (*type_get_object)(const void*);
    void* (*object_unbox)(void*);
    void (*field_get_value)(void*,const void*,void*);
    void (*field_static_get_value)(const void*,void*);
    uintptr_t (*gchandle_new)(void*,bool);
    void (*gchandle_free)(uintptr_t);
    uintptr_t (*array_length)(void*);
    void* (*object_new)(void*);
    void* (*array_new)(void*,uintptr_t);
    void* (*string_new)(const char*);
    const wchar_t* (*string_chars)(void*);
    int (*string_length)(void*);
    void (*field_set_value)(void*,const void*,void*);
    void (*field_set_value_object)(void*,const void*,void*);
    const void* (*class_get_methods)(void*,void**);
    const char* (*method_get_name)(const void*);
    unsigned (*method_get_param_count)(const void*);
    const void* (*method_get_param)(const void*,unsigned);
    char* (*type_get_name)(const void*);
    void (*free)(void*);
    void* (*method_get_object)(const void*,void*);
} api{};
static const void *findAll=nullptr,*aliveMethod=nullptr,*idMethod=nullptr,*gameObjectMethod=nullptr,*activeMethod=nullptr,*openMethod=nullptr;
static void* menuType=nullptr;
static uintptr_t menuTypeHandle=0;
static const void* swatchField=nullptr;
static std::map<int,bool> previous;
static unsigned attempts=0;
static bool initialized=false,failed=false;
static void* klass(const char* ns,const char* name) {
    size_t count=0;auto assemblies=api.domain_get_assemblies(api.domain_get(),&count);
    if(!assemblies||count>4096)return nullptr;
    for(size_t i=0;i<count;++i){auto c=api.class_from_name(api.assembly_get_image(assemblies[i]),ns,name);if(c)return c;}
    return nullptr;
}
static const void* method(void* c,const char* name,int args) {
    for(;c;c=api.class_get_parent(c)){auto m=api.class_get_method_from_name(c,name,args);if(m)return m;}return nullptr;
}
static const void* field(void* c,const char* name) {
    for(;c;c=api.class_get_parent(c)){auto f=api.class_get_field_from_name(c,name);if(f)return f;}return nullptr;
}
static void* invoke(const void* m,void* object,void** args=nullptr) {
    if(!m)return nullptr;void* exception=nullptr;auto result=api.runtime_invoke(m,object,args,&exception);
    if(exception){failed=true;log("STOP: managed exception during read-only discovery.\r\n");return nullptr;}return result;
}
static bool boolean(void* boxed){auto p=boxed?api.object_unbox(boxed):nullptr;return p&&*static_cast<bool*>(p);}
static int integer(void* boxed){auto p=boxed?api.object_unbox(boxed):nullptr;return p?*static_cast<int*>(p):-1;}
static bool alive(void* obj){void* args[]={obj};return obj&&boolean(invoke(aliveMethod,nullptr,args));}
static bool initialize() {
    auto library=GetModuleHandleW(L"GameAssembly.dll");if(!library)return false;
#define RESOLVE(name) api.name=reinterpret_cast<decltype(api.name)>(GetProcAddress(library,"il2cpp_" #name));if(!api.name){log("STOP: missing export il2cpp_" #name "\r\n");failed=true;return false;}
    RESOLVE(domain_get) RESOLVE(thread_current) RESOLVE(domain_get_assemblies) RESOLVE(assembly_get_image)
    RESOLVE(class_from_name) RESOLVE(class_get_parent) RESOLVE(class_get_method_from_name) RESOLVE(class_get_field_from_name)
    RESOLVE(object_get_class) RESOLVE(runtime_invoke) RESOLVE(class_get_type) RESOLVE(type_get_object) RESOLVE(object_unbox)
    RESOLVE(field_static_get_value) RESOLVE(field_get_value) RESOLVE(gchandle_new) RESOLVE(gchandle_free) RESOLVE(array_length)
    RESOLVE(object_new) RESOLVE(array_new) RESOLVE(string_new) RESOLVE(string_chars) RESOLVE(string_length) RESOLVE(field_set_value) RESOLVE(field_set_value_object)
    RESOLVE(class_get_methods) RESOLVE(method_get_name) RESOLVE(method_get_param_count) RESOLVE(method_get_param)
    RESOLVE(type_get_name) RESOLVE(free) RESOLVE(method_get_object)
#undef RESOLVE
    if(!api.domain_get()||!api.thread_current())return false;
    auto menu=klass("TPS.Game.UI","ItemColorPickerMenu");auto resources=klass("UnityEngine","Resources");
    auto object=klass("UnityEngine","Object");auto component=klass("UnityEngine","Component");auto go=klass("UnityEngine","GameObject");
    if(!menu||!resources||!object||!component||!go)return false;
    findAll=method(resources,"FindObjectsOfTypeAll",1);aliveMethod=method(object,"op_Implicit",1);idMethod=method(object,"GetInstanceID",0);
    gameObjectMethod=method(component,"get_gameObject",0);activeMethod=method(go,"get_activeInHierarchy",0);
    openMethod=method(menu,"get_IsOpeningOrOpen",0);swatchField=field(menu,"_widgetColorSwatch");
    if(!findAll||!aliveMethod||!idMethod||!gameObjectMethod||!activeMethod||!openMethod||!swatchField){failed=true;log("STOP: required picker API not found.\r\n");return false;}
    menuType=api.type_get_object(api.class_get_type(menu));if(!menuType)return false;
    menuTypeHandle=api.gchandle_new(menuType,false);if(!menuTypeHandle)return false;
    log("GAME THREAD READY: RGB/HEX drawer 0.6.10; no native game-code patches.\r\n");return true;
}
#include "drawer.h"
static void tick() {
    if(failed||GetCurrentThreadId()!=windowThread)return;
    static ULONGLONG dispatched=0;auto dispatchTime=GetTickCount64();if(dispatchTime-dispatched<30)return;dispatched=dispatchTime;
    if(!attempts&&!initialized){char line[120];snprintf(line,sizeof(line),"DISPATCH: callback thread=%lu expected=%lu\r\n",GetCurrentThreadId(),windowThread);log(line);}
    if(!initialized){
        static ULONGLONG started=GetTickCount64(),lastTry=0;
        if(dispatchTime-lastTry<500)return;
        lastTry=dispatchTime;++attempts;
        initialized=initialize();
        if(!initialized){if(dispatchTime-started>=120000){failed=true;log("STOP: runtime initialization timeout.\r\n");}return;}
    }
    drawer::update();
    if(failed){drawer::cleanup();return;}
    static ULONGLONG scanned=0;auto now=GetTickCount64();if(now-scanned<(drawer::menu?500:100))return;scanned=now;
    void* args[]={menuType};void* array=invoke(findAll,nullptr,args);if(!array||failed)return;
    const auto hold=api.gchandle_new(array,false);if(!hold){failed=true;return;}
    const auto count=api.array_length(array);
    if(count>128){api.gchandle_free(hold);failed=true;log("STOP: unexpected menu array size.\r\n");return;}
    // Unity 6 x64 array header, matching the verified previous project's layout.
    auto items=il2cpp_array_data<void*>(array);
    std::map<int,bool> current;
    for(uintptr_t i=0;i<count&&!failed;++i) {
        void* menu=items[i];if(!alive(menu))continue;
        auto go=invoke(gameObjectMethod,menu);if(!go)continue;
        const bool open=boolean(invoke(activeMethod,go))&&boolean(invoke(openMethod,menu));
        if(open&&!drawer::menu)drawer::attach(menu);
        const int id=integer(invoke(idMethod,menu));if(id==-1)continue;
        current[id]=open;auto old=previous.find(id);
        if(old==previous.end()||old->second!=open) {
            void* widget=nullptr;api.field_get_value(menu,swatchField,&widget);
            int capacity=-1; if(alive(widget))capacity=integer(invoke(method(api.object_get_class(widget),"get_MaxNumSwatches",0),widget));
            char line[200];snprintf(line,sizeof(line),"PICKER id=%d state=%s capacity=%d thread=%lu\r\n",id,open?"OPEN":"CLOSED",capacity,GetCurrentThreadId());log(line);
        }
    }
    api.gchandle_free(hold);
    for(const auto& old:previous)if(!current.count(old.first)){char line[100];snprintf(line,sizeof(line),"PICKER id=%d disappeared\r\n",old.first);log(line);}
    previous=std::move(current);
}
static LRESULT CALLBACK on_message(int code,WPARAM w,LPARAM l) {
    if(code>=0&&w==PM_REMOVE) {
        auto msg=reinterpret_cast<MSG*>(l);
        if(initialized&&!failed&&drawer::eyeFilter(msg)){msg->message=WM_NULL;msg->wParam=msg->lParam=0;}
        if(msg->hwnd==window&&msg->message==WM_KEYDOWN&&msg->wParam==VK_TAB&&initialized&&!failed&&!stopping.load()&&api.thread_current()){
            if(drawer::tabKey((GetKeyState(VK_SHIFT)&0x8000)!=0)){msg->message=WM_NULL;msg->wParam=msg->lParam=0;}
        }
        if(msg->message==WM_QUIT)stopping.store(true);
        if(msg->hwnd==window&&msg->message==message&&!stopping.load())tick();
    }
    return CallNextHookEx(nullptr,code,w,l);
}
static BOOL CALLBACK find_window(HWND candidate,LPARAM) {
    DWORD pid=0;auto thread=GetWindowThreadProcessId(candidate,&pid);wchar_t name[80]{};
    if(pid==GetCurrentProcessId()&&GetClassNameW(candidate,name,80)&&!wcscmp(name,L"UnityWndClass")){window=candidate;windowThread=thread;return FALSE;}return TRUE;
}
static void run(HMODULE self) {
    const auto directory=parent_path(module_path(self))+L"Logs";
    if(!CreateDirectoryW(directory.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return;
    auto path=directory+L"\\ColourPicker.log";
    logFile=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(logFile==INVALID_HANDLE_VALUE)return;
    log("RGB/HEX drawer prototype 0.6.10. Native colour edits only on committed user input.\r\n");
    for(int i=0;i<30&&!window;++i){EnumWindows(find_window,0);if(!window)Sleep(1000);}
    if(!window){log("STOP: Unity window not found.\r\n");CloseHandle(logFile);logFile=INVALID_HANDLE_VALUE;return;}
    message=RegisterWindowMessageW(L"TPM.ColourPicker.Drawer.0.6.10");
    HHOOK hook=message?SetWindowsHookExW(WH_GETMESSAGE,on_message,nullptr,windowThread):nullptr;
    if(!hook){log("STOP: message hook could not be installed.\r\n");CloseHandle(logFile);logFile=INVALID_HANDLE_VALUE;return;}
    // No Unity calls from this worker. The callback uses only the known window
    // thread and checks it is already registered with IL2CPP before discovery.
    while(IsWindow(window)&&!stopping.load()){PostMessageW(window,message,0,0);Sleep(50);}
    stopping.store(true);UnhookWindowsHookEx(hook);
    // Keep the Type root until process exit; don't call IL2CPP from this worker
    // during teardown. No menu pointers or menu roots survive a discovery tick.
    log("Discovery dispatcher stopped (window closed).\r\n");
    // Keep the handle valid to process exit: an already-running callback can
    // finish after UnhookWindowsHookEx returns.
}
}







