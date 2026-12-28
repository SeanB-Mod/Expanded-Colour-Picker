#pragma once
#include "palette_png.h"
#include "arrow_assets.h"
// Included inside lifecycle; the host invokes this only on the Unity thread.
namespace drawer {
using C=colour::RGBA;
static constexpr bool detailedDiagnostics=false;
struct V2{float x,y;};
struct V3{float x,y,z;};
struct Rect{float x,y,w,h;};
static void *menu=nullptr,*root=nullptr,*tab=nullptr,*toggle=nullptr,*arrow=nullptr,*status=nullptr;
static void *inputs[4]{},*sinks[4]{},*font=nullptr,*paperSprite=nullptr,*buttonSprite=nullptr,*headerSprite=nullptr;
static C paperColor{1,1,1,1},buttonColor{1,1,1,1},headerColor{.08f,.63f,.8f,1};
static void *paperMaterial=nullptr,*headerMaterial=nullptr,*closeSprite=nullptr,*closeIcon=nullptr;
static void* headingDonor=nullptr;
static void *ownedIconTexture=nullptr,*ownedIconSprite=nullptr;
static void *arrowTextures[2]{},*arrowSprites[2]{},*arrowGraphic=nullptr;
static std::vector<void*> raycasterRegistrations;
static std::vector<void*> nativeCanvases;
static void *drawerCanvas=nullptr,*tabCanvas=nullptr;
static std::vector<void*> paletteRoots,paletteCanvases,paletteGroups;
static void paletteClose();
static void eyeClose();
static void eyeSort(int order,int layer);
static std::vector<uintptr_t> holds;
static void *rootGroup=nullptr,*tabGroup=nullptr;
static std::vector<std::vector<void*>> menuGroups;
static bool expanded=false;
static C last{-1,-1,-1,-1};
static void hold(void* o){if(o)holds.push_back(api.gchandle_new(o,false));}
static void* cls(void* o){return o?api.object_get_class(o):nullptr;}
static void* call(void* o,const char* name,int n=0,void** args=nullptr){if(!o)return nullptr;auto m=method(cls(o),name,n);if(!m){log(name);log(": required drawer method missing\r\n");failed=true;return nullptr;}return invoke(m,o,args);}
static const void* typed(void* c,const char* name,int n,unsigned index,const char* type) {
    for(;c;c=api.class_get_parent(c)){void* it=nullptr;while(auto m=api.class_get_methods(c,&it)){
        if(strcmp(api.method_get_name(m),name)||api.method_get_param_count(m)!=static_cast<unsigned>(n))continue;
        auto text=api.type_get_name(api.method_get_param(m,index));bool match=text&&!strcmp(text,type);if(text)api.free(text);if(match)return m;
    }}return nullptr;
}
static void* ref(void* o,const char* name){void* v=nullptr;auto f=o?field(cls(o),name):nullptr;if(f)api.field_get_value(o,f,&v);return v;}
static void* boxedField(void* o,const char* name){
    auto f=o?field(cls(o),name):nullptr;
    return f?api.field_get_value_object(f,o):nullptr;
}
template<class T> static T value(void* o,const char* name){
    // IL2CPP owns the destination buffer, even if a game update changes the field size.
    auto box=boxedField(o,name);
    auto type=cls(box);
    unsigned alignment=0;
    if(type&&api.class_is_valuetype(type)&&api.class_value_size(type,&alignment)==static_cast<int>(sizeof(T))){
        if(auto data=api.object_unbox(box)){T result{};memcpy(&result,data,sizeof(result));return result;}
    }
    failed=true;
    log("STOP: missing or incompatible picker value field: ");log(name);log("\r\n");
    return {};
}
static void setref(void* o,const char* name,void* v){void* a[]={v};call(o,name,1,a);}
template<class T> static void set(void* o,const char* name,T v){void* a[]={&v};call(o,name,1,a);}
static std::string str(void* s){if(!s)return {};int n=api.string_length(s);if(n<0||n>4096)return {};auto p=api.string_chars(s);std::string result;for(int i=0;i<n;++i)result.push_back(p[i]<128?static_cast<char>(p[i]):'?');return result;}
static void text(void* o,const std::string& s){setref(o,"set_text",api.string_new(s.c_str()));}
static void* type(void* c){return c?api.type_get_object(api.class_get_type(c)):nullptr;}
static void* go(void* c){return invoke(gameObjectMethod,c);}
static void* transform(void* g){return call(g,"get_transform");}
static void active(void* g,bool on){set(g,"SetActive",on);}
static void* add(void* g,const char* ns,const char* name){auto c=klass(ns,name);auto m=typed(cls(g),"AddComponent",1,0,"System.Type");if(!c||!m){failed=true;return nullptr;}void* a[]={type(c)};return invoke(m,g,a);}
static void* make(const char* name,void* parent){
    auto c=klass("UnityEngine","GameObject");if(!c){failed=true;return nullptr;}
    void* g=api.object_new(c);hold(g);void* a[]={api.string_new(name)};auto ctor=typed(c,".ctor",1,0,"System.String");if(!ctor){failed=true;return nullptr;}invoke(ctor,g,a);
    active(g,false);add(g,"UnityEngine","RectTransform");bool world=false;void* pa[]={parent,&world};call(transform(g),"SetParent",2,pa);
    set(g,"set_layer",integer(call(go(parent),"get_layer")));return g;
}
static void rect(void* g,float x,float y,float w,float h,float ax=0,float ay=1,float px=0,float py=1){
    auto t=transform(g);set(t,"set_anchorMin",V2{ax,ay});set(t,"set_anchorMax",V2{ax,ay});set(t,"set_pivot",V2{px,py});set(t,"set_sizeDelta",V2{w,h});set(t,"set_anchoredPosition",V2{x,y});
}
static void* image(void* g,void* sprite,C color,bool raycast=true){auto im=add(g,"UnityEngine.UI","Image");setref(im,"set_sprite",sprite);set(im,"set_color",color);set(im,"set_raycastTarget",raycast);if(sprite)set(im,"set_type",1);return im;}
static void* label(void* parent,const char* name,const std::string& s,float x,float y,float w,float h,float size,C color){
    auto g=make(name,parent);rect(g,x,y,w,h);auto t=add(g,"TMPro","TextMeshProUGUI");setref(t,"set_font",font);set(t,"set_fontSize",size);set(t,"set_color",color);set(t,"set_raycastTarget",false);set(t,"set_alignment",513);text(t,s);active(g,true);return t;
}
static std::vector<void*> children(void* component,const char* ns,const char* name){
    // This game's IL2CPP build retains the non-generic overload on GameObject,
    // not Component. Resolve and invoke on the owning GameObject explicitly.
    std::vector<void*> result;auto c=klass(ns,name);auto owner=go(component);
    auto m=owner?typed(cls(owner),"GetComponentsInChildren",2,0,"System.Type"):nullptr;
    if(!c||!m){char error[220];snprintf(error,sizeof(error),"COMPONENT LOOKUP FAILED: %s.%s class=%d owner=%d GameObject overload=%d\r\n",ns,name,c!=nullptr,owner!=nullptr,m!=nullptr);log(error);failed=true;return result;}
    bool yes=true;void* a[]={type(c),&yes};auto arr=invoke(m,owner,a);if(!arr)return result;auto h=api.gchandle_new(arr,false);auto n=api.array_length(arr);
    if(n<=4096){auto p=il2cpp_array_data<void*>(arr);for(uintptr_t i=0;i<n;++i)if(alive(p[i]))result.push_back(p[i]);}
    // Components remain owned by the rooted menu during the same UI operation.
    api.gchandle_free(h);return result;
}
static bool bind(void* event,void* target,const char* setter,int targetArgs=1){
    if(!event||!target)return false;auto addListener=method(cls(event),"AddListener",1);auto targetMethod=method(cls(target),setter,targetArgs);
    auto create=typed(klass("System","Delegate"),"CreateDelegate",3,2,"System.Reflection.MethodInfo");
    if(!addListener||!targetMethod||!create)return false;
    auto delegateType=api.type_get_object(api.method_get_param(addListener,0));auto reflection=api.method_get_object(targetMethod,cls(target));
    void* args[]={delegateType,target,reflection};auto delegate=invoke(create,nullptr,args);if(!delegate)return false;hold(delegate);
    void* listen[]={delegate};invoke(addListener,event,listen);return !failed;
}
// The native decorative Background and ColourPickerPanel deliberately reject
// input. Own groups skip those two, but mirror menu/ancestor input restrictions.
static void cacheMenuGroups(){
    for(auto t=call(menu,"get_transform");t;t=call(t,"get_parent")){
        std::vector<void*> level;auto owner=go(t);
        auto m=typed(cls(owner),"GetComponents",1,0,"System.Type");
        void* args[]={type(klass("UnityEngine","CanvasGroup"))};
        auto arr=invoke(m,owner,args);if(arr&&api.array_length(arr)<128){
            auto objects=il2cpp_array_data<void*>(arr);
            for(uintptr_t j=0;j<api.array_length(arr);++j)if(objects[j]){hold(objects[j]);level.push_back(objects[j]);}
        }
        menuGroups.push_back(level);
    }
}
static void syncInputGroups(){
    bool interact=true,blocks=true;
    for(const auto& level:menuGroups){bool stop=false;
        for(auto group:level)if(alive(group)&&boolean(call(group,"get_isActiveAndEnabled"))){
            interact=boolean(call(group,"get_interactable"))&&interact;
            blocks=boolean(call(group,"get_blocksRaycasts"))&&blocks;
            stop=boolean(call(group,"get_ignoreParentGroups"))||stop;
        }
        if(stop)break;
    }
    for(auto group:{rootGroup,tabGroup})if(group){set(group,"set_interactable",interact);set(group,"set_blocksRaycasts",blocks);}
    for(auto group:paletteGroups){set(group,"set_interactable",interact);set(group,"set_blocksRaycasts",blocks);}
}
static void* inputGroup(void* owner){auto group=add(owner,"UnityEngine","CanvasGroup");set(group,"set_ignoreParentGroups",true);return group;}
static void syncSorting(){
    int order=0,layer=0;for(auto canvas:nativeCanvases)if(alive(canvas)){int n=integer(call(canvas,"get_sortingOrder"));if(n>=order){order=n;layer=integer(call(canvas,"get_sortingLayerID"));}}
    for(auto canvas:paletteCanvases){set(canvas,"set_overrideSorting",true);set(canvas,"set_sortingLayerID",layer);set(canvas,"set_sortingOrder",++order);}
    for(auto canvas:{drawerCanvas,tabCanvas})if(canvas){set(canvas,"set_overrideSorting",true);set(canvas,"set_sortingLayerID",layer);set(canvas,"set_sortingOrder",++order);}
    eyeSort(order,layer);
}
#include "tooltips.h"
static void loadArrow(int index,const unsigned char* png,size_t size){
    auto bytes=api.array_new(klass("System","Byte"),size);hold(bytes);memcpy(il2cpp_array_data<BYTE>(bytes),png,size);
    auto tex=api.object_new(klass("UnityEngine","Texture2D"));hold(tex);arrowTextures[index]=tex;
    int n=2;void* ctor[]={&n,&n};call(tex,".ctor",2,ctor);bool discard=true;void* args[]={tex,bytes,&discard};
    if(!boolean(invoke(typed(klass("UnityEngine","ImageConversion"),"LoadImage",3,1,"System.Byte[]"),nullptr,args))){failed=true;return;}
    set(tex,"set_filterMode",1);Rect bounds{0,0,static_cast<float>(integer(call(tex,"get_width"))),static_cast<float>(integer(call(tex,"get_height")))};V2 pivot{.5f,.5f};
    void* create[]={tex,&bounds,&pivot};arrowSprites[index]=invoke(typed(klass("UnityEngine","Sprite"),"Create",3,0,"UnityEngine.Texture2D"),nullptr,create);hold(arrowSprites[index]);
}
static void cleanup(){
    destroyPickerTips();arrowTip=nullptr;
    eyeClose();
    paletteClose();
    for(auto registration:raycasterRegistrations)call(registration,"Unregister");
    raycasterRegistrations.clear();nativeCanvases.clear();drawerCanvas=tabCanvas=nullptr;
    auto destroy=typed(klass("UnityEngine","Object"),"Destroy",1,0,"UnityEngine.Object");
    for(auto g:paletteRoots)if(g&&alive(g)){active(g,false);void* a[]={g};if(destroy)invoke(destroy,nullptr,a);}
    paletteRoots.clear();paletteCanvases.clear();paletteGroups.clear();
    for(auto g:{root,tab})if(g&&alive(g)){active(g,false);void* a[]={g};if(destroy)invoke(destroy,nullptr,a);}
    for(auto asset:{ownedIconSprite,ownedIconTexture})if(asset&&alive(asset)){void* args[]={asset};if(destroy)invoke(destroy,nullptr,args);}ownedIconSprite=ownedIconTexture=nullptr;
    for(int i=0;i<2;++i){for(auto asset:{arrowSprites[i],arrowTextures[i]})if(asset&&alive(asset)){void* args[]={asset};invoke(destroy,nullptr,args);}arrowSprites[i]=arrowTextures[i]=nullptr;}arrowGraphic=nullptr;
    root=tab=menu=toggle=arrow=status=nullptr;rootGroup=tabGroup=nullptr;menuGroups.clear();for(int i=0;i<4;++i)inputs[i]=sinks[i]=nullptr;
    for(auto h:holds)if(h)api.gchandle_free(h);holds.clear();font=paperSprite=buttonSprite=headerSprite=nullptr;expanded=false;last={-1,-1,-1,-1};
    paperMaterial=headerMaterial=closeSprite=closeIcon=nullptr;
    headingDonor=nullptr;
}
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
static C currentColour(){C c=last;int owner=aquariumColour(0,c);if(owner==0)c=value<C>(boxedField(menu,"_colors"),"Color");return c;}
static void sync(C c){for(int i=0;i<4;++i){if(boolean(call(inputs[i],"get_isFocused")))continue;auto s=i==3?colour::hextext(c):std::to_string(colour::byte(i==0?c.r:i==1?c.g:c.b));setref(inputs[i],"SetTextWithoutNotify",api.string_new(s.c_str()));}last=c;}
static void* sprite_of(void* im){auto s=call(im,"get_overrideSprite");return s?s:call(im,"get_sprite");}
static void applyStockColour(C next){
        auto picker=ref(menu,"_widgetColorPicker");auto hField=picker?field(cls(picker),"_hue"):nullptr;auto sField=picker?field(cls(picker),"_saturation"):nullptr;auto vField=picker?field(cls(picker),"_value"):nullptr;
        auto picked=method(cls(menu),"OnColorPicked",1);auto slider=picker?ref(picker,"_sliderValue"):nullptr;
        if(!hField||!sField||!vField||!picked||!slider){failed=true;return;}
        float h,s,v;colour::hsv(next,h,s,v);api.field_set_value(picker,hField,&h);api.field_set_value(picker,sField,&s);api.field_set_value(picker,vField,&v);
        set(slider,"SetValueWithoutNotify",v);call(picker,"UpdateReticle");call(picker,"UpdateValueGradient");
        void* args[]={&next};invoke(picked,menu,args); // exactly one retail colour callback
}
#include "swatches.h"
#include "eyedropper.h"
static void attach(void* candidate){
    static int attemptId=0,tries=0;static ULONGLONG attempted=0;
    int candidateId=integer(invoke(idMethod,candidate));auto now=GetTickCount64();
    if(candidateId!=attemptId){attemptId=candidateId;tries=0;attempted=now;return;}
    if(tries>=5||now-attempted<(tries?250:100))return;attempted=now;++tries;
    invoke(method(klass("UnityEngine","Canvas"),"ForceUpdateCanvases",0),nullptr);
    menu=candidate;hold(menu);
    // Sample only visuals in the active picker; no donor scripts or callbacks
    // are cloned. Newly created controls have their own native Unity events.
    std::vector<void*> scopes{menu};
    for(auto fieldName:{"_simultaneousPanels","_inSequencePanels"}){
        auto arr=ref(menu,fieldName);if(!arr)continue;auto count=api.array_length(arr);
        if(count<=32){auto entries=il2cpp_array_data<void*>(arr);for(uintptr_t i=0;i<count;++i)if(alive(entries[i]))scopes.push_back(entries[i]);}
    }
    std::vector<void*> texts,images;
    for(auto scope:scopes){auto ts=children(scope,"TMPro","TMP_Text");texts.insert(texts.end(),ts.begin(),ts.end());auto ims=children(scope,"UnityEngine.UI","Image");images.insert(images.end(),ims.begin(),ims.end());}
    for(auto t:texts){font=call(t,"get_font");if(font)break;}
    for(auto t:texts){auto s=str(call(t,"get_text"));if(s=="Choose Colour"||s=="Choose Color"){headingDonor=t;break;}}
    if(!font){
        // The title can live in a sibling header rather than the menu subtree.
        auto parent=call(call(menu,"get_transform"),"get_parent");
        if(parent)for(auto t:children(parent,"TMPro","TMP_Text")){font=call(t,"get_font");if(font)break;}
    }
    void* background=nullptr;float best=0;
    for(auto im:images){
        auto sprite=sprite_of(im);
        auto t=call(im,"get_rectTransform");auto box=call(t,"get_rect");auto data=box?api.object_unbox(box):nullptr;if(!data)continue;Rect r=*static_cast<Rect*>(data);
        if(detailedDiagnostics&&tries==1){char row[360];auto name=str(call(im,"get_name"));snprintf(row,sizeof(row),"THEME IMAGE name=%s rect=%.1fx%.1f sprite=%s\r\n",name.c_str(),r.w,r.h,sprite?"yes":"no");log(row);}
        if(!sprite)continue;
        if(r.w>100&&r.h>100&&r.w*r.h>best){best=r.w*r.h;background=im;paperSprite=sprite;auto col=call(im,"get_color");if(col)paperColor=*static_cast<C*>(api.object_unbox(col));}
        auto col=call(im,"get_color");if(col){auto c=*static_cast<C*>(api.object_unbox(col));if(c.b>.4f&&c.g>.3f&&c.r<.4f){headerSprite=sprite;headerColor=c;}}
    }
    auto addButton=ref(menu,"_buttonAdd");if(addButton){auto ims=children(addButton,"UnityEngine.UI","Image");float largest=0;for(auto im:ims){auto sprite=sprite_of(im);if(!sprite)continue;auto box=call(call(im,"get_rectTransform"),"get_rect");auto data=box?api.object_unbox(box):nullptr;if(!data)continue;auto r=*static_cast<Rect*>(data);if(r.w*r.h<=largest)continue;largest=r.w*r.h;buttonSprite=sprite;auto col=call(im,"get_color");if(col)buttonColor=*static_cast<C*>(api.object_unbox(col));}}
    // Use the enabled state's green asset even when Add is currently disabled.
    auto normal=ref(ref(addButton,"_stateData"),"Normal");auto idle=ref(normal,"Idle");
    if(idle){buttonSprite=idle;buttonColor=value<C>(normal,"IdleTint");}
    char summary[240];snprintf(summary,sizeof(summary),"THEME attempt=%d scopes=%llu texts=%llu images=%llu font=%d panel=%d paper=%d button=%d error=%d\r\n",tries,static_cast<unsigned long long>(scopes.size()),static_cast<unsigned long long>(texts.size()),static_cast<unsigned long long>(images.size()),font!=nullptr,background!=nullptr,paperSprite!=nullptr,buttonSprite!=nullptr,failed);log(summary);
    if(!font||!background||!paperSprite||!buttonSprite||failed){log("DRAWER: theme not ready; picker unchanged. Bounded retry permitted.\r\n");cleanup();return;}
    // The largest Background is the outer shadow, not the parchment face.
    for(auto im:images){auto box=call(call(im,"get_rectTransform"),"get_rect");if(!box)continue;auto r=*static_cast<Rect*>(api.object_unbox(box));auto name=str(call(im,"get_name"));
        if(name=="Background"&&r.w>600&&r.w<640&&r.h>1000){paperSprite=sprite_of(im);paperMaterial=call(im,"get_material");paperColor={1,1,1,1};}
        if(name=="Background"&&r.w>580&&r.h>90&&r.h<130){headerSprite=sprite_of(im);headerMaterial=call(im,"get_material");headerColor={1,1,1,1};}
        if(name=="Background"&&r.w>90&&r.w<100&&r.h>75&&r.h<90)closeSprite=sprite_of(im);
        if(name=="Icon"&&r.w>38&&r.w<45&&r.h>38&&r.h<46)closeIcon=sprite_of(im);
    }
    auto parent=call(background,"get_rectTransform");
    root=make("TPM RGB HEX Drawer",parent);rect(root,-30,0,270,260,0,0,1,0);set(transform(root),"set_localScale",V3{2,2,1});
    auto shadow=make("Drawer dark backing",transform(root));rect(shadow,-5,31,280,297);image(shadow,nullptr,{.08f,.07f,.10f,.42f},false);active(shadow,true);
    auto face=make("Drawer parchment",transform(root));rect(face,0,0,270,260);auto paper=image(face,paperSprite,paperColor);set(paper,"set_pixelsPerUnitMultiplier",2.f);if(paperMaterial)setref(paper,"set_material",paperMaterial);active(face,true);
    rootGroup=inputGroup(root);cacheMenuGroups();
    void* paletteSprite=nullptr;
    auto bytes=api.array_new(klass("System","Byte"),sizeof(palette_png));hold(bytes);
    memcpy(il2cpp_array_data<BYTE>(bytes),palette_png,sizeof(palette_png));
    ownedIconTexture=api.object_new(klass("UnityEngine","Texture2D"));hold(ownedIconTexture);
    int initial=2;void* ctorArgs[]={&initial,&initial};call(ownedIconTexture,".ctor",2,ctorArgs);
    bool discardCpuCopy=true;void* loadArgs[]={ownedIconTexture,bytes,&discardCpuCopy};
    auto loaded=invoke(typed(klass("UnityEngine","ImageConversion"),"LoadImage",3,1,"System.Byte[]"),nullptr,loadArgs);
    if(!boolean(loaded)){failed=true;log("DRAWER ICON: bundled PNG could not be decoded.\r\n");}
    else {set(ownedIconTexture,"set_filterMode",2);set(ownedIconTexture,"set_anisoLevel",2);Rect bounds{0,0,static_cast<float>(integer(call(ownedIconTexture,"get_width"))),static_cast<float>(integer(call(ownedIconTexture,"get_height")))};V2 pivot{.5f,.5f};
        void* createArgs[]={ownedIconTexture,&bounds,&pivot};ownedIconSprite=invoke(typed(klass("UnityEngine","Sprite"),"Create",3,0,"UnityEngine.Texture2D"),nullptr,createArgs);hold(ownedIconSprite);paletteSprite=ownedIconSprite;
        if(!paletteSprite)failed=true;else log("DRAWER ICON: bundled user PNG loaded; no game asset dependency.\r\n");
    }
    auto rt=transform(root);auto heading=make("Drawer heading",rt);rect(heading,0,58,270,54);auto blue=make("Blue title ribbon",transform(heading));rect(blue,0,0,248,58);auto head=image(blue,headerSprite,headerColor,false);active(blue,true);set(head,"set_type",1);set(head,"set_pixelsPerUnitMultiplier",2.f);if(headerMaterial)setref(head,"set_material",headerMaterial);auto title=label(transform(heading),"Heading text","Colour Values",61,0,176,54,22,{1,.96f,.8f,1});set(title,"set_fontStyle",1);set(title,"set_alignment",4097);
    if(headingDonor){setref(title,"set_font",call(headingDonor,"get_font"));setref(title,"set_fontSharedMaterial",call(headingDonor,"get_fontSharedMaterial"));auto col=call(headingDonor,"get_color");if(col)set(title,"set_color",*static_cast<C*>(api.object_unbox(col)));set(title,"set_fontStyle",1);set(title,"set_alignment",4097);}active(heading,true);
    const char* names[]={"R","G","B","HEX"};
    for(int i=0;i<4&&!failed;++i){
        float y=-30.f-i*46.f;auto caption=label(rt,"Field label",names[i],20,y,48,30,20,{.19f,.40f,.54f,1});set(caption,"set_fontStyle",1);
        auto g=make(names[i],rt);rect(g,82,y,152,30);auto bg=image(g,nullptr,{1,.975f,.87f,1});
        auto txt=label(transform(g),"Input text","",9,0,134,30,18,{.19f,.40f,.54f,1});
        inputs[i]=add(g,"TMPro","TMP_InputField");setref(inputs[i],"set_textComponent",txt);setref(inputs[i],"set_textViewport",transform(g));setref(inputs[i],"set_targetGraphic",bg);set(inputs[i],"set_characterLimit",i==3?7:3);set(inputs[i],"set_lineType",0);
        sinks[i]=label(rt,"Commit receiver","\x01",0,0,1,1,1,{0,0,0,0});active(go(sinks[i]),false);
        auto event=call(inputs[i],"get_onEndEdit");if(!bind(event,sinks[i],"set_text")){failed=true;log("DRAWER: native input event binding failed.\r\n");}
        active(g,true);
    }
    status=label(rt,"Validation","",18,-222,234,24,17,{.35f,.27f,.12f,1});
    tab=make("RGB HEX expansion tab",parent);rect(tab,0,260,46,46,0,0,.5f,.5f);auto arrowButton=make("RGB HEX arrow button",transform(tab));rect(arrowButton,0,0,46,46,.5f,.5f,.5f,.5f);auto tabImage=image(arrowButton,buttonSprite,buttonColor);active(arrowButton,true);
    tabGroup=inputGroup(tab);syncInputGroups();
    // Native subpanels have their own canvases, so sibling order alone cannot
    // place the overlapping tab above them. Keep the order local to this menu.
    nativeCanvases=children(menu,"UnityEngine","Canvas");for(auto c:nativeCanvases)hold(c);int topOrder=0,sortingLayer=0;for(auto canvas:nativeCanvases){int order=integer(call(canvas,"get_sortingOrder"));if(order>=topOrder){topOrder=order;sortingLayer=integer(call(canvas,"get_sortingLayerID"));}}
    for(auto owner:{root,tab}){auto canvas=add(owner,"UnityEngine","Canvas");if(owner==root)drawerCanvas=canvas;else tabCanvas=canvas;set(canvas,"set_overrideSorting",true);set(canvas,"set_sortingLayerID",sortingLayer);set(canvas,"set_sortingOrder",++topOrder);add(owner,"UnityEngine.UI","GraphicRaycaster");}
    // The game separately tracks raycasters for world-click suppression.
    // Register only our two subtrees; unregister them before destroying UI.
    auto registrationClass=klass("TPS.Core.Input","GraphicRaycasters");
    if(!registrationClass){failed=true;log("DRAWER: game raycaster registry unavailable.\r\n");}
    else for(auto owner:{root,tab}){auto registration=api.object_new(registrationClass);hold(registration);call(registration,".ctor");raycasterRegistrations.push_back(registration);setref(registration,"Register",owner);
        auto registered=ref(registration,"_raycasters");if(!registered||api.array_length(registered)!=1){failed=true;log("DRAWER: expected one owned raycaster per registry.\r\n");}}
    if(!failed)log("DRAWER INPUT: both owned raycasters registered with game InputManager.\r\n");
    set(transform(tab),"set_localScale",V3{2,2,1});
    arrow=make("Expansion chevron",transform(arrowButton));rect(arrow,0,0,22,26,.5f,.5f,.5f,.5f);
    loadArrow(0,arrowLeftPng,sizeof(arrowLeftPng));loadArrow(1,arrowRightPng,sizeof(arrowRightPng));
    arrowGraphic=image(arrow,arrowSprites[0],{1,1,1,1},false);set(arrowGraphic,"set_type",0);set(arrowGraphic,"set_preserveAspect",false);active(arrow,true);
    toggle=add(arrowButton,"UnityEngine.UI","Toggle");setref(toggle,"set_targetGraphic",tabImage);set(toggle,"set_interactable",true);set(toggle,"SetIsOnWithoutNotify",false);
    auto toggleEvent=ref(toggle,"onValueChanged");if(!bind(toggleEvent,root,"SetActive")){failed=true;log("DRAWER: native toggle event binding failed.\r\n");}
    auto close=make("Close colour values",transform(heading));rect(close,0,0,56,43,1,.5f,1,.5f);auto closeImage=image(close,closeSprite,{1,1,1,1});set(closeImage,"set_type",0);
    call(transform(close),"SetAsFirstSibling");
    if(closeIcon){auto icon=make("Close icon",transform(heading));rect(icon,-21.5f,0,20,20,1,.5f,.5f,.5f);image(icon,closeIcon,{1,1,1,1},false);active(icon,true);}else label(transform(close),"Close X","X",9,-5,28,33,28,{.9f,.1f,0,1});
    auto closeButton=add(close,"UnityEngine.UI","Button");setref(closeButton,"set_targetGraphic",closeImage);if(!bind(call(closeButton,"get_onClick"),toggle,"InternalToggle",0)){failed=true;log("DRAWER: close binding failed.\r\n");}active(close,true);
    auto frame=make("Palette icon frame",transform(heading));rect(frame,-3,3,56,60);image(frame,nullptr,{1,1,1,1},false);active(frame,true);
    auto frameFace=make("Palette frame dark inset",transform(frame));rect(frameFace,3,-3,50,54);image(frameFace,nullptr,{.24f,.23f,.21f,1},false);active(frameFace,true);
    if(paletteSprite){auto icon=make("Palette rug icon",transform(frame));rect(icon,0,0,39,43,.5f,.5f,.5f,.5f);set(transform(icon),"set_localEulerAngles",V3{0,0,12});auto graphic=image(icon,paletteSprite,{1,1,1,1},false);set(graphic,"set_type",0);set(graphic,"set_preserveAspect",true);active(icon,true);}

    arrowTip=pickerTooltip(arrowButton,ref(menu,"_buttonAdd"),"Open RGB / HEX",true);
    if(!failed){paletteAttach(parent);if(failed){paletteDetach();failed=false;log("PALETTE: setup failed; native swatches and RGB/HEX retained.\r\n");}}
    if(!failed){eyeAttach();if(failed){eyeClose();failed=false;log("EYEDROPPER: setup failed; existing picker retained.\r\n");}}
    if(!failed){sync(currentColour());active(root,false);active(tab,true);tries=0;log("DRAWER READY: collapsed RGB/HEX drawer attached using native font/panel/button assets.\r\n");
        char row[300];snprintf(row,sizeof(row),"TAB INPUT: interactable=%d active=%d layer=%d\r\n",boolean(call(toggle,"IsInteractable")),boolean(call(tab,"get_activeInHierarchy")),integer(call(tab,"get_layer")));log(row);
        if(detailedDiagnostics)for(auto ancestor=transform(tab);ancestor;ancestor=call(ancestor,"get_parent")){
            auto owner=go(ancestor);snprintf(row,sizeof(row),"TAB ANCESTOR: %s layer=%d\r\n",str(call(owner,"get_name")).c_str(),integer(call(owner,"get_layer")));log(row);
            auto lookup=typed(cls(owner),"GetComponents",1,0,"System.Type");void* args[]={type(klass("UnityEngine","Component"))};auto arr=lookup?invoke(lookup,owner,args):nullptr;
            if(arr&&api.array_length(arr)<128){auto objects=il2cpp_array_data<void*>(arr);for(uintptr_t j=0;j<api.array_length(arr);++j){if(!objects[j])continue;auto name=api.type_get_name(api.class_get_type(cls(objects[j])));if(!name)continue;
                if(strstr(name,"Canvas")||strstr(name,"Mask")||strstr(name,"Raycast")){snprintf(row,sizeof(row),"  INPUT COMPONENT: %s\r\n",name);log(row);}
                if(!strcmp(name,"UnityEngine.CanvasGroup")){snprintf(row,sizeof(row),"  GROUP interactable=%d blocksRaycasts=%d ignoreParentGroups=%d\r\n",boolean(call(objects[j],"get_interactable")),boolean(call(objects[j],"get_blocksRaycasts")),boolean(call(objects[j],"get_ignoreParentGroups")));log(row);}api.free(name);
            }}
        }
    }
    if(failed)cleanup();
}
static void update(){
    if(!menu)return;
    if(!alive(menu)||!boolean(invoke(openMethod,menu))||!boolean(invoke(activeMethod,go(menu)))){cleanup();log("DRAWER CLOSED: owned UI and handles released.\r\n");return;}
    syncInputGroups();syncSorting();updatePickerTips();
    const bool on=boolean(call(toggle,"get_isOn"));if(on!=expanded){expanded=on;log(on?"DRAWER TOGGLE: expanded\r\n":"DRAWER TOGGLE: collapsed\r\n");setref(arrowGraphic,"set_sprite",arrowSprites[on?1:0]);tooltipText(arrowTip,on?"Close RGB / HEX":"Open RGB / HEX");if(on)sync(currentColour());else for(auto sink:sinks)text(sink,"\x01");}
    if(!expanded){paletteTick();if(menu&&!failed)eyeUpdate();return;}
    auto raw=str(call(inputs[3],"get_text"));std::string clean;unsigned digits=0;
    for(size_t j=0;j<raw.size();++j){char c=raw[j];if(j==0&&c=='#')clean+=c;else if(digits<6&&((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F'))){clean+=c;++digits;}}
    if(clean!=raw){setref(inputs[3],"SetTextWithoutNotify",api.string_new(clean.c_str()));set(inputs[3],"set_caretPosition",static_cast<int>(clean.size()));}
    set(inputs[3],"set_characterLimit",7);
    bool editing=false;for(auto input:inputs)editing=editing||boolean(call(input,"get_isFocused"));
    C current=currentColour();
    for(int i=0;i<4&&!failed;++i){
        std::string committed=str(call(sinks[i],"get_text"));if(committed=="\x01")continue;text(sinks[i],"\x01");
        C next=current;bool valid=false;
        if(i==3)valid=colour::hex(committed,next);
        else {int n=0;valid=colour::channel(committed,n);if(valid){float v=n/255.f;if(i==0)next.r=v;else if(i==1)next.g=v;else next.b=v;}}
        if(!valid){text(status,i==3?"Use #RRGGBB":"Use a value from 0 to 255");continue;}
        int owner=aquariumColour(1,next);
        if(owner!=0){
            if(owner==1){paletteObserve();current=next;sync(current);text(status,"");log("COLOUR: aquarium bridge handled manual edit.\r\n");}
            else text(status,"Aquarium colour editing unavailable");
            continue; // Never fall through to retail item callbacks for an aquarium.
        }
        applyStockColour(next);
        if(!failed){paletteObserve();current=next;sync(current);text(status,"");log("COLOUR: committed manual value through stock OnColorPicked.\r\n");}
    }
    if(!editing&&!failed&&(memcmp(&last,&current,sizeof(current))))sync(current);
    if(!failed)paletteTick();
    if(menu&&!failed)eyeUpdate();
}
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

}






