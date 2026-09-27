#include "colour.h"
#include <cassert>
#include <cstring>
#include <cstdio>
struct Input {bool focused=false;std::string text,pending;};
static Input field[4];static void* inputs[]={&field[0],&field[1],&field[2],&field[3]};
static bool failed=false,expanded=true;static void* menu=(void*)1;static void* openMethod=nullptr;
static colour::RGBA current{17/255.f,34/255.f,51/255.f,1};
static bool alive(void*){return true;}static bool boolean(void* p){return p!=nullptr;}
static void* invoke(void*,void*){return (void*)1;}static void log(const char*){}
static void sync(){for(int i=0;i<4;++i)if(!field[i].focused)field[i].text=i==3?colour::hextext(current):std::to_string(colour::byte(i==0?current.r:i==1?current.g:current.b));}
static void* call(void* p,const char* name){auto f=(Input*)p;
 if(!strcmp(name,"get_isFocused"))return f->focused?(void*)1:nullptr;
 if(!strcmp(name,"Select")){for(auto& x:field)if(x.focused){x.pending=x.text;x.focused=false;}}
 if(!strcmp(name,"ActivateInputField"))f->focused=true;
 return nullptr;
}
static void set(void* p,const char* name,bool){assert(!strcmp(name,"DeactivateInputField"));auto f=(Input*)p;if(f->focused){f->pending=f->text;f->focused=false;}}
static void update(){for(int i=0;i<4;++i)if(!field[i].pending.empty()){auto s=field[i].pending;field[i].pending.clear();if(i==3){colour::hex(s,current);}else{int n;if(colour::channel(s,n)){if(i==0)current.r=n/255.f;if(i==1)current.g=n/255.f;if(i==2)current.b=n/255.f;}}sync();}}
static bool tabKey(bool reverse){
    if(failed||!expanded||!menu||!alive(menu)||!boolean(invoke(openMethod,menu)))return false;
    for(int i=0;i<4;++i)if(boolean(call(inputs[i],"get_isFocused"))){
        // Finish the native end-edit event and refresh HEX before it gains focus.
        set(inputs[i],"DeactivateInputField",false);
        if(failed)return true;
        update();
        if(failed||!menu||!expanded)return true;
        auto next=inputs[(i+(reverse?3:1))%4];call(next,"Select");call(next,"ActivateInputField");log("DRAWER: keyboard field navigation.\r\n");return true;
    }
    return false;
}
int main(){sync();field[2].focused=true;field[2].text="200";
 assert(tabKey(false));update();assert(field[3].focused);assert(field[3].text=="#1122C8");
 for(int i=0;i<4;++i){assert(tabKey(false));update();assert(colour::byte(current.b)==200);}
 field[3].text="#123456";assert(tabKey(true));update();assert(field[2].focused);assert(field[2].text=="86");
 for(int i=0;i<4;++i){assert(tabKey(true));update();assert(colour::hextext(current)=="#123456");}
 field[2].text="999";assert(tabKey(false));update();assert(colour::hextext(current)=="#123456");
 for(auto& f:field)f.focused=false;assert(!tabKey(false));
 puts("PASS: B edit survives full Tab cycle; HEX-to-B Shift+Tab refreshes first; reverse cycle, invalid input and no focus covered");}
