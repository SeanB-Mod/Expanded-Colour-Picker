#pragma once
#include <atomic>
#include "il2cpp_array_layout.h"
#include "picker_cache.h"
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
    void* (*field_get_value_object)(const void*,void*);
    bool (*class_is_valuetype)(void*);
    int (*class_value_size)(void*,unsigned*);
    void (*field_static_get_value)(const void*,void*);
    uintptr_t (*gchandle_new)(void*,bool);
    void (*gchandle_free)(uintptr_t);
    void* (*gchandle_get_target)(uintptr_t);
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
static PickerCache<128> pickerCache;
static ULONGLONG nextDiscovery=0;
static bool discoveryRequested=false;
static unsigned attempts=0;
static bool initialized=false,failed=false;

// Diagnostic timing only: one aggregate line per 30 seconds; no per-frame logs.
struct DiscoveryTiming {
    LARGE_INTEGER started{};
    static unsigned long long calls,total,max;
    DiscoveryTiming(){QueryPerformanceCounter(&started);}
    ~DiscoveryTiming(){
        LARGE_INTEGER finished{},frequency{};QueryPerformanceCounter(&finished);QueryPerformanceFrequency(&frequency);
        if(frequency.QuadPart<=0)return;
        auto micros=static_cast<unsigned long long>((finished.QuadPart-started.QuadPart)*1000000/frequency.QuadPart);
        ++calls;total+=micros;if(micros>max)max=micros;
    }
};
unsigned long long DiscoveryTiming::calls=0,DiscoveryTiming::total=0,DiscoveryTiming::max=0;
static void reportDiscoveryTiming(ULONGLONG now){
    static ULONGLONG previous=0;if(!previous){previous=now;return;}
    if(now-previous<30000)return;
    char line[256];snprintf(line,sizeof(line),"PROFILE discovery: elapsed_ms=%llu scans=%llu total_us=%llu max_us=%llu; scope=full menu discovery, excludes drawer update.\r\n",
        static_cast<unsigned long long>(now-previous),DiscoveryTiming::calls,DiscoveryTiming::total,DiscoveryTiming::max);
    log(line);previous=now;DiscoveryTiming::calls=DiscoveryTiming::total=DiscoveryTiming::max=0;
}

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
    RESOLVE(field_static_get_value) RESOLVE(field_get_value) RESOLVE(gchandle_new) RESOLVE(gchandle_free) RESOLVE(gchandle_get_target) RESOLVE(array_length)
    RESOLVE(field_get_value_object) RESOLVE(class_is_valuetype) RESOLVE(class_value_size)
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
    log("GAME THREAD READY: Expanded Colour Picker v1.0.1 RGB/HEX drawer.\r\n");return true;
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
    reportDiscoveryTiming(dispatchTime);
    drawer::update();
    if(failed){drawer::cleanup();return;}
    if(drawer::menu)return;
    if(GetForegroundWindow()!=window)return;
    static ULONGLONG polled=0;auto now=GetTickCount64();if(now-polled<100)return;polled=now;
    auto target=[](uintptr_t h){return api.gchandle_get_target(h);};
    auto release=[](uintptr_t h){api.gchandle_free(h);};
    auto inspect=[](void* candidate){
        if(failed||drawer::menu)return;
        auto go=invoke(gameObjectMethod,candidate);if(!go||failed)return;
        if(boolean(invoke(activeMethod,go))&&boolean(invoke(openMethod,candidate)))drawer::attach(candidate);
    };
    pickerCache.poll(target,alive,release,inspect);
    if(failed){pickerCache.clear(release);drawer::cleanup();return;}
    if(drawer::menu){discoveryRequested=false;return;}
    // Reuse live closed menus. Discover on user activation, cache loss, or a
    // five-second safety fallback for menus created by unobserved input paths.
    static ULONGLONG lastDiscovery=0;
    bool due=now>=nextDiscovery||(!pickerCache.count&&now-lastDiscovery>=1000);
    if(discoveryRequested&&now-lastDiscovery>=250)due=true;
    if(!due)return;
    discoveryRequested=false;lastDiscovery=now;nextDiscovery=now+(pickerCache.count?5000:1000);
    DiscoveryTiming discoveryTiming;
    void* args[]={menuType};void* array=invoke(findAll,nullptr,args);if(!array||failed)return;
    const auto hold=api.gchandle_new(array,false);if(!hold){failed=true;return;}
    const auto count=api.array_length(array);
    if(count>128){api.gchandle_free(hold);failed=true;log("STOP: unexpected menu array size.\r\n");return;}
    auto items=il2cpp_array_data<void*>(array);
    for(uintptr_t i=0;i<count&&!failed;++i){
        void* candidate=items[i];if(!alive(candidate)||failed)continue;
        if(!pickerCache.add(candidate,target,[](void* object){return api.gchandle_new(object,false);})){failed=true;log("STOP: picker cache capacity/root failure.\r\n");break;}
        inspect(candidate);
    }
    api.gchandle_free(hold);
    if(failed){pickerCache.clear(release);drawer::cleanup();}
}

static LRESULT CALLBACK on_message(int code,WPARAM w,LPARAM l) {
    if(code>=0&&w==PM_REMOVE) {
        auto msg=reinterpret_cast<MSG*>(l);
        if(initialized&&!failed&&drawer::eyeFilter(msg)){msg->message=WM_NULL;msg->wParam=msg->lParam=0;}
        if(msg->hwnd==window&&msg->message==WM_KEYDOWN&&msg->wParam==VK_TAB&&initialized&&!failed&&!stopping.load()&&api.thread_current()){
            if(drawer::tabKey((GetKeyState(VK_SHIFT)&0x8000)!=0)){msg->message=WM_NULL;msg->wParam=msg->lParam=0;}
        }
        if(msg->hwnd==window&&(msg->message==WM_LBUTTONUP||
           (msg->message==WM_KEYUP&&(msg->wParam==VK_RETURN||msg->wParam==VK_SPACE))))discoveryRequested=true;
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
    log("Expanded Colour Picker v1.0.1. Native colour edits only on committed user input.\r\n");
    for(int i=0;i<30&&!window;++i){EnumWindows(find_window,0);if(!window)Sleep(1000);}
    if(!window){log("STOP: Unity window not found.\r\n");CloseHandle(logFile);logFile=INVALID_HANDLE_VALUE;return;}
    message=RegisterWindowMessageW(L"TPM.ColourPicker.Drawer.0.6.13");
    HHOOK hook=message?SetWindowsHookExW(WH_GETMESSAGE,on_message,nullptr,windowThread):nullptr;
    if(!hook){log("STOP: message hook could not be installed.\r\n");CloseHandle(logFile);logFile=INVALID_HANDLE_VALUE;return;}
    // No Unity calls from this worker. The callback uses only the known window
    // thread and checks it is already registered with IL2CPP before discovery.
    while(IsWindow(window)&&!stopping.load()){PostMessageW(window,message,0,0);Sleep(50);}
    stopping.store(true);UnhookWindowsHookEx(hook);
    // Keep the Type root until process exit; don't call IL2CPP from this worker
    // during teardown. Bounded picker roots are released on the game thread when
    // their Unity objects die; remaining roots live until process exit.
    log("Discovery dispatcher stopped (window closed).\r\n");
    // Keep the handle valid to process exit: an already-running callback can
    // finish after UnhookWindowsHookEx returns.
}
}







