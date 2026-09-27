#include <vector>
#include <cassert>
#include <cstring>
#include <cstdio>
struct C{float r,g,b,a;};
struct Toggle{bool enabled;int state;};struct Graphic{void* sprite;C color;};
struct Theme{void* idle;void* hover;void* icon;C idleTint,hoverTint;};
struct PaletteActionVisual{void *toggle,*background,*icon,*fallbackIcon,*normal,*locked;};
static std::vector<PaletteActionVisual> paletteActionVisuals;
static void* call(void* o,const char* n){auto t=(Toggle*)o;return !strcmp(n,"get_interactable")?(void*)&t->enabled:(void*)&t->state;}
static bool boolean(void* o){return *(bool*)o;}static int integer(void* o){return *(int*)o;}
static void* ref(void* o,const char* n){auto t=(Theme*)o;return !strcmp(n,"Idle")?t->idle:!strcmp(n,"Hover")?t->hover:t->icon;}
template<class T>static T value(void* o,const char* n){auto t=(Theme*)o;return !strcmp(n,"IdleTint")?t->idleTint:t->hoverTint;}
static void setref(void* o,const char*,void* p){((Graphic*)o)->sprite=p;}
static void set(void* o,const char*,C c){((Graphic*)o)->color=c;}
static void palettePaintActions(){
    for(auto& a:paletteActionVisuals){
        bool enabled=boolean(call(a.toggle,"get_interactable"));
        int state=integer(call(a.toggle,"get_currentSelectionState"));
        auto data=enabled?a.normal:a.locked;bool hover=enabled&&(state==1||state==2);
        auto sprite=ref(data,hover?"Hover":"Idle");if(!sprite)sprite=ref(data,"Idle");
        setref(a.background,"set_sprite",sprite);set(a.background,"set_color",value<C>(data,hover?"HoverTint":"IdleTint"));
        if(a.icon){auto icon=ref(data,"ChildIcon");setref(a.icon,"set_sprite",icon?icon:a.fallbackIcon);}
    }
}

int main(){
 Toggle t{true,0};Graphic bg{},icon{};Theme normal{(void*)1,(void*)2,nullptr,{0,1,0,1},{.1f,1,0,1}},locked{(void*)3,nullptr,(void*)4,{.6f,.6f,.5f,1},{}};
 paletteActionVisuals.push_back({&t,&bg,&icon,(void*)5,&normal,&locked});
 palettePaintActions();assert(bg.sprite==(void*)1&&bg.color.a==1&&icon.sprite==(void*)5);
 t.state=1;palettePaintActions();assert(bg.sprite==(void*)2&&bg.color.r==.1f);
 t.enabled=false;t.state=4;palettePaintActions();assert(bg.sprite==(void*)3&&bg.color.r==.6f&&bg.color.a==1&&icon.sprite==(void*)4);
 t.enabled=true;t.state=0;palettePaintActions();assert(bg.sprite==(void*)1&&icon.sprite==(void*)5);
 puts("PASS: native normal/hover/locked sprite and tint; disabled stays opaque; native icon and fallback restore.");
}
