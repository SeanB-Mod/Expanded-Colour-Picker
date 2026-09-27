#include <cassert>
#include <cstring>
#include <cstdio>
struct Obj{bool enabled;};static Obj manager{true},mouse{true},keyboard{true};static bool failed=false,failDisable=false,hasMouse=true,hasKeyboard=true,hasManager=true;static int disables=0,enables=0;static bool lastKeep=false;
static void* klass(const char*,const char* name){return (void*)name;}
static void* method(void* c,const char* name,int){return (void*)(!strcmp(name,"get_current")?(const char*)c:name);}
static void* invoke(void* m,void*,void** a=nullptr){auto n=(const char*)m;if(!strcmp(n,"get_Instance"))return &manager;if(!strcmp(n,"Mouse"))return hasMouse?&mouse:nullptr;if(!strcmp(n,"Keyboard"))return hasKeyboard?&keyboard:nullptr;if(!strcmp(n,"DisableDevice")){lastKeep=*(bool*)a[1];++disables;if(failDisable){failed=true;return nullptr;}((Obj*)a[0])->enabled=false;}if(!strcmp(n,"EnableDevice")){++enables;((Obj*)a[0])->enabled=true;}return nullptr;}
static void* call(void* o,const char* n){if(!strcmp(n,"get_InputManager"))return hasManager?&manager:nullptr;return ((Obj*)o)->enabled?(void*)1:nullptr;}
static bool boolean(void* p){return p!=nullptr;}
static void set(void* o,const char*,bool value){((Obj*)o)->enabled=value;}
static void hold(void*){}
static void log(const char*){}
#include "eyedropper_input.h"
int main(){
 assert(eyePauseInput());assert(!manager.enabled&&!mouse.enabled&&!keyboard.enabled&&lastKeep);manager.enabled=mouse.enabled=keyboard.enabled=true;eyeMaintainInput();assert(!manager.enabled&&!mouse.enabled&&!keyboard.enabled);eyeRestoreInput();assert(manager.enabled&&mouse.enabled&&keyboard.enabled);int before=enables;eyeRestoreInput();assert(enables==before);
 manager.enabled=false;keyboard.enabled=false;assert(eyePauseInput());eyeRestoreInput();assert(!manager.enabled&&!keyboard.enabled&&mouse.enabled);
 manager.enabled=true;keyboard.enabled=true;failDisable=true;assert(!eyePauseInput());assert(manager.enabled&&mouse.enabled&&keyboard.enabled);failDisable=false;failed=false;
 hasMouse=hasKeyboard=false;assert(eyePauseInput());eyeRestoreInput();assert(manager.enabled);hasManager=false;assert(!eyePauseInput());eyeRestoreInput();
 puts("PASS: Unity input disabled during sampling; original disabled states preserved; restore idempotent; failed pause rolls back; absent devices/manager handled.");
}
