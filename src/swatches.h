#pragma once
#include "palette_store.h"
// Colour Picker owns the view; the game owns the saved list.
static constexpr int paletteCapacity=35,paletteColumns=7,paletteRows=5;
struct PaletteTile {void *toggle=nullptr,*image=nullptr,*outline=nullptr;};
struct HiddenPaletteControl {void* object;bool wasActive;};
static PaletteTile paletteTiles[paletteCapacity];
struct PaletteActionVisual {void *toggle,*background,*icon,*fallbackIcon,*normal,*locked;};
static std::vector<PaletteActionVisual> paletteActionVisuals;
static std::vector<HiddenPaletteControl> paletteHidden;
static void *paletteMeta=nullptr,*paletteList=nullptr,*palettePanel=nullptr;
static void *paletteAdd=nullptr,*paletteDelete=nullptr,*paletteReset=nullptr,*paletteResetDonor=nullptr,*palettePaper=nullptr;
static V2 palettePaperSize{},palettePaperPosition{};
struct PaperChild {void* tr;V2 size,position;};
static std::vector<PaperChild> paperChildren;
static C paletteObserved{};
static int paletteSelected=-1;
static bool paletteReady=false;
using AquariumPaletteBridge=int(__cdecl*)(void*,unsigned);
static bool paletteAquariumOwner=false,paletteAquariumClaimed=false;
static int aquariumPalette(unsigned operation){
    auto mod=GetModuleHandleW(L"TPM-AquaColour.dll");
    auto bridge=mod?reinterpret_cast<AquariumPaletteBridge>(GetProcAddress(mod,"TPM_Aquarium_PaletteBridgeV1")):nullptr;
    return bridge?bridge(menu,operation):0;
}

template<class T> static T unboxValue(void* box){return box?*static_cast<T*>(api.object_unbox(box)):T{};}
static bool sameColour(C a,C b){return colour::byte(a.r)==colour::byte(b.r)&&colour::byte(a.g)==colour::byte(b.g)&&colour::byte(a.b)==colour::byte(b.b);}
static void* metagame(){void* result=nullptr;auto f=field(klass("TPS.Game","Metagame"),"<Instance>k__BackingField");if(f)api.field_static_get_value(f,&result);return result;}

static void* paletteNative=nullptr;
static PaletteScope paletteScope{};
static std::wstring paletteSavePath;
static PaletteSnapshot paletteSaved{},palettePending{};
static bool paletteHaveSaved=false,paletteSavePending=false,palettePrimaryHealthy=false;
static bool paletteScopeNow(PaletteScope& scope){
    auto meta=metagame();auto history=ref(meta,"<CareerPlaythroughHistory>k__BackingField");
    void* app=nullptr;auto f=field(klass("TPS.Core","App"),"<Instance>k__BackingField");if(f)api.field_static_get_value(f,&app);
    auto saves=ref(app,"_saveSystem"),context=ref(saves,"_context");
    if(!history||!app||!saves||!context)return false;
    if(value<bool>(app,"<IsQuitting>k__BackingField")||value<bool>(app,"<IsLoading>k__BackingField"))return false;
    auto name=api.type_get_name(api.class_get_type(cls(context)));std::string kind=name?name:"";if(name)api.free(name);
    unsigned mode=kind=="TPS.Game.CareerSaveSystemContext"?1:kind=="TPS.Game.SandboxSaveSystemContext"?2:0;
    int slot=value<int>(saves,"_currentSaveSlot");if(!mode||slot<0)return false;
    scope={mode,static_cast<unsigned>(slot),value<unsigned>(history,"CareerPlaythroughID"),value<unsigned long long>(history,"DatePlaythroughStarted")};
    return scope.started!=0;
}
static bool paletteFlush(){
    if(!paletteSavePending)return true;
    if(!paletteWriteFile(paletteSavePath,palettePending,palettePrimaryHealthy)){
        log("PALETTE SAVE: extra swatches could not be written; retaining pending snapshot for retry.\r\n");return false;
    }
    paletteSaved=palettePending;paletteHaveSaved=true;paletteSavePending=false;palettePrimaryHealthy=true;return true;
}
static bool paletteStorageOpen(){
    if(!paletteFlush()||!paletteScopeNow(paletteScope))return false;
    HMODULE self=nullptr;if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&paletteStorageOpen),&self))return false;
    auto folder=parent_path(module_path(self))+L"Saves";
    if(!CreateDirectoryW(folder.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
    paletteSavePath=folder+L"\\ColourPicker-"+std::to_wstring(paletteScope.mode)+L"-"+std::to_wstring(paletteScope.slot)+L"-"+std::to_wstring(paletteScope.career)+L"-"+std::to_wstring(paletteScope.started)+L".bin";
    int primary=paletteReadFile(paletteSavePath,paletteScope,paletteSaved);palettePrimaryHealthy=primary==1;
    int backup=primary==1?0:paletteReadFile(paletteSavePath+L".bak",paletteScope,paletteSaved);
    paletteHaveSaved=primary==1||backup==1;
    if(!paletteHaveSaved&&(primary<0||backup<0)){log("PALETTE SAVE: damaged storage retained; extra-swatch editing disabled.\r\n");return false;}
    if(backup==1)log("PALETTE SAVE: recovered extra swatches from backup.\r\n");
    return true;
}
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
static Rect localBounds(void* component,void* parent){
    auto tr=call(component,"get_transform");Rect r=unboxValue<Rect>(call(tr,"get_rect"));
    V3 points[]={{r.x,r.y,0},{r.x+r.w,r.y+r.h,0}};
    for(auto& p:points){void* a[]={&p};p=unboxValue<V3>(call(tr,"TransformPoint",1,a));void* b[]={&p};p=unboxValue<V3>(call(parent,"InverseTransformPoint",1,b));}
    return {points[0].x,points[0].y,points[1].x-points[0].x,points[1].y-points[0].y};
}
static void hidePaletteControl(void* component){
    if(!component||!alive(component))return;auto g=go(component);
    for(auto h:paletteHidden)if(h.object==g)return;
    hold(g);paletteHidden.push_back({g,boolean(call(g,"get_activeSelf"))});active(g,false);
}
static void paletteClose(){
    paletteFlush();paletteReady=false;
    bool restoreControls=!paletteAquariumOwner||aquariumPalette(0)==1;
    if(palettePaper&&alive(palettePaper)){set(palettePaper,"set_sizeDelta",palettePaperSize);set(palettePaper,"set_anchoredPosition",palettePaperPosition);}
    for(auto child:paperChildren)if(restoreControls&&alive(child.tr)){set(child.tr,"set_sizeDelta",child.size);set(child.tr,"set_anchoredPosition",child.position);}
    paperChildren.clear();
    for(auto h:paletteHidden)if(restoreControls&&alive(h.object))active(h.object,h.wasActive);
    if(paletteAquariumClaimed)aquariumPalette(2);
    paletteAquariumOwner=paletteAquariumClaimed=false;
    paletteHidden.clear();palettePaper=nullptr;paletteMeta=paletteList=palettePanel=paletteNative=nullptr;
    paletteAdd=paletteDelete=paletteReset=paletteResetDonor=nullptr;paletteSelected=-1;
    for(auto& tile:paletteTiles)tile={};
    paletteActionVisuals.clear();
}
static void paletteDetach(){
    paletteClose();
    // Drawer registrations are created before palette registrations.
    while(raycasterRegistrations.size()>2){call(raycasterRegistrations.back(),"Unregister");raycasterRegistrations.pop_back();}
    auto destroy=typed(klass("UnityEngine","Object"),"Destroy",1,0,"UnityEngine.Object");
    for(auto g:paletteRoots)if(g&&alive(g)){active(g,false);void* a[]={g};invoke(destroy,nullptr,a);}
    paletteRoots.clear();paletteCanvases.clear();paletteGroups.clear();
}
static void paletteSurface(void* g){
    paletteRoots.push_back(g);paletteGroups.push_back(inputGroup(g));
    auto canvas=add(g,"UnityEngine","Canvas");paletteCanvases.push_back(canvas);
    add(g,"UnityEngine.UI","GraphicRaycaster");
    auto registration=api.object_new(klass("TPS.Core.Input","GraphicRaycasters"));hold(registration);call(registration,".ctor");
    raycasterRegistrations.push_back(registration);setref(registration,"Register",g);
    auto registered=ref(registration,"_raycasters");
    if(!registered||api.array_length(registered)!=1){log("PALETTE: raycaster registration failed.\r\n");failed=true;}
}
static int paletteCount(){return paletteList?integer(call(paletteList,"get_Count")):-1;}
static C paletteColour(int index){void* a[]={&index};return unboxValue<C>(call(paletteList,"get_Item",1,a));}
static void paletteDirty(){palettePersist();}
static void clearRetailSelection(){int none=-1;auto f=field(cls(menu),"_swatchIndex");if(f)api.field_set_value(menu,f,&none);}
static void paletteObserve(){
    if(!paletteReady||failed)return;
    C now=currentColour();
    if(!sameColour(now,paletteObserved)&&paletteSelected>=0&&paletteSelected<paletteCount()){
        C opaque=now;opaque.a=1;void* a[]={&paletteSelected,&opaque};call(paletteList,"set_Item",2,a);if(!failed)paletteDirty();
    }
    paletteObserved=now;
}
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
static void palettePaint(){
    int count=paletteCount();
    for(int i=0;i<paletteCapacity;++i){
        auto& t=paletteTiles[i];C color=i<count?paletteColour(i):C{0,0,0,0};
        set(t.image,"set_color",color);active(t.outline,i==paletteSelected);
        set(t.toggle,"set_interactable",i<count);
    }
    set(paletteAdd,"set_interactable",count>=0&&count<paletteCapacity);
    set(paletteDelete,"set_interactable",paletteSelected>=0&&paletteSelected<count);
    palettePaintActions();
}
static bool palettePressed(void* control){if(!control||!boolean(call(control,"get_isOn")))return false;set(control,"SetIsOnWithoutNotify",false);return true;}
static void paletteAppend(){
    int count=paletteCount();if(count<0||count>=paletteCapacity)return;
    C c=currentColour();c.a=1;void* a[]={&c};call(paletteList,"Add",1,a);
    if(!failed&&paletteCount()==count+1){paletteSelected=count;paletteObserved=c;paletteDirty();log("PALETTE: added shared swatch.\r\n");}
}
static void palettePick(int index){
    if(index<0||index>=paletteCount()||index>=paletteCapacity)return;
    C c=paletteColour(index);clearRetailSelection();int owner=aquariumColour(1,c);
    if(owner<0){log("PALETTE: aquarium rejected swatch; no retail callback used.\r\n");return;}
    if(owner==0)applyStockColour(c);
    if(!failed){paletteSelected=index;paletteObserved=currentColour();sync(paletteObserved);}
}
static void paletteRemove(){
    if(paletteSelected<0||paletteSelected>=paletteCount())return;
    void* a[]={&paletteSelected};call(paletteList,"RemoveAt",1,a);paletteSelected=-1;if(!failed)paletteDirty();
}
static void paletteUpdate(){
    if(!paletteReady)return;
    if(ref(paletteMeta,"SwatchColors")!=paletteNative){log("PALETTE: shared palette replaced externally; restoring native swatches, keeping drawer.\r\n");paletteDetach();return;}
    if(!paletteList){failed=true;return;}
    for(auto h:paletteHidden)if(alive(h.object)&&boolean(call(h.object,"get_activeSelf")))active(h.object,false);
    clearRetailSelection();paletteObserve();
    int count=paletteCount();if(count<0||count>4096){failed=true;return;}
    if(paletteSelected>=count)paletteSelected=-1;
    if(palettePressed(paletteReset)){
        paletteSelected=-1;call(paletteResetDonor,"ForcePrimaryPress");
        if(!alive(menu)||!boolean(invoke(openMethod,menu))){cleanup();return;}
        paletteObserved=currentColour();sync(paletteObserved);
    }
    if(palettePressed(paletteAdd))paletteAppend();
    if(palettePressed(paletteDelete))paletteRemove();
    for(int i=0;i<paletteCapacity&&!failed;++i)if(palettePressed(paletteTiles[i].toggle)){
        if(i<paletteCount())palettePick(i);
    }
    if(!failed)palettePaint();
}
static void paletteTick(){paletteUpdate();if(failed){paletteDetach();failed=false;log("PALETTE: runtime failure isolated; RGB/HEX retained.\r\n");}}
static void* paletteAction(void* donor,void* parent,const char* name,Rect r){
    Rect p=unboxValue<Rect>(call(parent,"get_rect"));
    auto g=make(name,parent);rect(g,r.x-p.x,r.y+r.h-p.y,r.w,r.h,0,0,0,1);paletteSurface(g);
    auto bg=image(g,buttonSprite,buttonColor);
    void *iconGraphic=nullptr,*fallbackIcon=nullptr;
    auto icon=ref(donor,"_childGraphic");if(icon){auto sprite=sprite_of(icon);if(sprite){
        Rect ir=localBounds(icon,call(donor,"get_transform"));
        Rect dr=unboxValue<Rect>(call(call(donor,"get_transform"),"get_rect"));
        auto child=make("Native action icon",transform(g));rect(child,ir.x-dr.x,ir.y+ir.h-dr.y,ir.w,ir.h,0,0,0,1);
        iconGraphic=image(child,sprite,{1,1,1,1},false);fallbackIcon=sprite;active(child,true);
    }}
    auto t=add(g,"UnityEngine.UI","Toggle");setref(t,"set_targetGraphic",bg);set(t,"SetIsOnWithoutNotify",false);active(g,true);
    // Selectable's default fade is not the game's locked/grey appearance.
    set(t,"set_transition",0);
    auto states=ref(donor,"_stateData"),normal=ref(states,"Normal"),locked=ref(states,"Locked");
    if(!normal||!locked||!ref(normal,"Idle")||!ref(locked,"Idle")){failed=true;log("PALETTE: native action states unavailable.\r\n");return t;}
    paletteActionVisuals.push_back({t,bg,iconGraphic,fallbackIcon,normal,locked});
    pickerTooltip(g,donor,strstr(name,"Add")?"New Swatch":strstr(name,"Delete")?"Delete Swatch":"Reset Colour");
    return t;
}
static void paletteAttach(void* parent){
    C ownership{};int owner=aquariumColour(0,ownership);
    if(owner<0||(owner==1&&aquariumPalette(0)!=1)){log("PALETTE: optional aquarium handover unavailable; native controls retained.\r\n");return;}
    paletteAquariumOwner=owner==1;
    auto widget=ref(menu,"_widgetColorSwatch"),buttons=ref(widget,"_buttons");
    paletteMeta=metagame();paletteList=ref(paletteMeta,"SwatchColors");
    if(!widget||!buttons||api.array_length(buttons)<2||!paletteList||!field(cls(paletteMeta),"_hasUnsavedChangesLowImportance")){
        log("PALETTE: required shared palette unavailable; retaining native swatches.\r\n");paletteMeta=paletteList=nullptr;return;
    }
    if(!paletteStorageOpen()){log("PALETTE: scoped extra storage unavailable; retaining native palette.\r\n");paletteMeta=paletteList=nullptr;return;}
    hold(paletteMeta);hold(paletteList);
    auto wrappers=il2cpp_array_data<void*>(buttons);
    auto first=ref(wrappers[0],"_imageColor");if(!first){failed=true;return;}
    Rect bounds=localBounds(first,parent);
    float left=bounds.x,right=bounds.x+bounds.w,top=bounds.y+bounds.h;
    for(uintptr_t i=1;i<api.array_length(buttons);++i){auto im=ref(wrappers[i],"_imageColor");if(!im)continue;auto r=localBounds(im,parent);if(r.x<left)left=r.x;if(r.x+r.w>right)right=r.x+r.w;if(r.y+r.h>top)top=r.y+r.h;}
    float width=right-left,gap=10.f,tile=(width-gap*(paletteColumns-1))/paletteColumns;
    Rect action=localBounds(ref(menu,"_buttonAdd"),parent);
    float available=top-(action.y+action.h+18.f);
    if(tile*paletteRows+gap*(paletteRows-1)>available)tile=(available-gap*(paletteRows-1))/paletteRows;
    if(width<200||width>1000||tile<30||tile>120){log("PALETTE: unexpected native layout; retaining native swatches.\r\n");paletteMeta=paletteList=nullptr;return;}
    float height=tile*paletteRows+gap*(paletteRows-1);
    gap=(width-tile*paletteColumns)/(paletteColumns-1);
    float best=1e9f;Rect paperBounds{};
    for(auto im:children(menu,"UnityEngine.UI","Image")){Rect r=localBounds(im,parent);
        if(r.x<=left-1&&r.x+r.w>=right+1&&r.y<bounds.y&&r.y+r.h>=top&&r.w*r.h<best&&sprite_of(im)){
            best=r.w*r.h;palettePaper=call(im,"get_rectTransform");paperBounds=r;
        }
    }
    if(!palettePaper){log("PALETTE: swatch backing not found; retaining native swatches.\r\n");paletteMeta=paletteList=nullptr;return;}
    hold(palettePaper);palettePaperSize=unboxValue<V2>(call(palettePaper,"get_sizeDelta"));palettePaperPosition=unboxValue<V2>(call(palettePaper,"get_anchoredPosition"));
    float extension=paperBounds.y-(top-height-18.f);
    if(extension>0){
        Rect own=unboxValue<Rect>(call(palettePaper,"get_rect"));
        float extra=extension*own.h/paperBounds.h;V2 pivot=unboxValue<V2>(call(palettePaper,"get_pivot"));
        std::vector<V3> positions;std::vector<Rect> sizes;
        int childCount=integer(call(palettePaper,"get_childCount"));
        for(int i=0;i<childCount;++i){void* a[]={&i};auto tr=call(palettePaper,"GetChild",1,a);if(!method(cls(tr),"get_rect",0))continue;
            hold(tr);paperChildren.push_back({tr,unboxValue<V2>(call(tr,"get_sizeDelta")),unboxValue<V2>(call(tr,"get_anchoredPosition"))});
            positions.push_back(unboxValue<V3>(call(tr,"get_position")));sizes.push_back(unboxValue<Rect>(call(tr,"get_rect")));
        }
        set(palettePaper,"set_sizeDelta",V2{palettePaperSize.x,palettePaperSize.y+extra});
        set(palettePaper,"set_anchoredPosition",V2{palettePaperPosition.x,palettePaperPosition.y-extra*(1-pivot.y)});
        for(size_t i=0;i<paperChildren.size();++i){auto child=paperChildren[i];Rect now=unboxValue<Rect>(call(child.tr,"get_rect"));set(child.tr,"set_sizeDelta",V2{child.size.x+sizes[i].w-now.w,child.size.y+sizes[i].h-now.h});set(child.tr,"set_position",positions[i]);}
    }
    Rect pr=unboxValue<Rect>(call(parent,"get_rect"));
    palettePanel=make("TPM 35 shared swatches",parent);rect(palettePanel,left-pr.x,top-pr.y,width,height,0,0,0,1);paletteSurface(palettePanel);
    image(palettePanel,nullptr,{1,1,1,0});
    auto sprite=sprite_of(first);
    for(int i=0;i<paletteCapacity&&!failed;++i){
        auto g=make("Shared colour swatch",transform(palettePanel));rect(g,(i%paletteColumns)*(tile+gap),-(i/paletteColumns)*(tile+10.f),tile,tile);
        auto& t=paletteTiles[i];t.image=image(g,sprite,{1,1,1,1});t.toggle=add(g,"UnityEngine.UI","Toggle");setref(t.toggle,"set_targetGraphic",t.image);set(t.toggle,"SetIsOnWithoutNotify",false);
        t.outline=make("Selected swatch border",transform(g));rect(t.outline,0,0,tile,tile);
        for(int edge=0;edge<4;++edge){auto e=make("Border",transform(t.outline));rect(e,edge==1?tile-3:0,edge==3?-tile+3:0,edge<2?3:tile,edge<2?tile:3);image(e,nullptr,{1,.82f,.13f,1},false);active(e,true);}
        active(g,true);
    }
    const char* names[]={"_buttonAdd","_buttonReset","_buttonDelete"};void* donors[3]{};
    for(int i=0;i<3;++i)donors[i]=ref(menu,names[i]);
    // Native layout can collapse/recenter when Reset is hidden. Give the
    // replacement controls a stable three-slot row instead of copying stale positions.
    float actionCenter=pr.x+pr.w*.5f,actionGap=10.f;
    Rect actionSlots[3];for(int i=0;i<3;++i)actionSlots[i]={actionCenter+(i-1)*(action.w+actionGap)-action.w*.5f,action.y,action.w,action.h};
    paletteAdd=paletteAction(donors[0],parent,"TPM Add shared swatch",actionSlots[0]);
    paletteReset=paletteAction(donors[1],parent,"TPM Reset item colour",actionSlots[1]);paletteResetDonor=donors[1];hold(paletteResetDonor);
    paletteDelete=paletteAction(donors[2],parent,"TPM Delete shared swatch",actionSlots[2]);
    if(failed)return;
    // Keep a private combined list. Publish an identical ten-colour prefix to
    // invalidate any Aquarium cached selection without changing saved colours.
    auto nativeOriginal=paletteList;int nativeCount=paletteCount();
    if(nativeCount<0||nativeCount>35){failed=true;return;}
    auto combined=api.object_new(cls(nativeOriginal));hold(combined);call(combined,".ctor");
    paletteNative=api.object_new(cls(nativeOriginal));hold(paletteNative);call(paletteNative,".ctor");
    for(int i=0;i<nativeCount&&!failed;++i){C c=paletteColour(i);void* a[]={&c};call(combined,"Add",1,a);if(i<10)call(paletteNative,"Add",1,a);}
    if(nativeCount<=10&&paletteHaveSaved)for(unsigned i=0;i<paletteSaved.count&&!failed;++i){C c=paletteSaved.extra[i];void* a[]={&c};call(combined,"Add",1,a);}
    if(failed)return;
    if(paletteAquariumOwner){
        if(aquariumPalette(1)!=1){failed=true;return;}
        paletteAquariumClaimed=true;
    }
    if(!publishPalette(paletteNative))return;paletteList=combined;
    for(auto w:children(menu,"TPS.Game.UI","WidgetColorSwatch"))hidePaletteControl(w);
    for(auto button:children(menu,"TPS.Core.UI","UIButton")){
        auto name=str(call(button,"get_name"));for(auto donor:donors){auto dn=str(call(donor,"get_name"));
            if(button==donor||name==dn||name==dn+"(Clone)"){hidePaletteControl(button);break;}
        }
    }
    paletteSelected=paletteAquariumOwner?-1:value<int>(menu,"_swatchIndex");if(paletteSelected<0||paletteSelected>=paletteCount())paletteSelected=-1;clearRetailSelection();paletteObserved=currentColour();paletteReady=true;palettePaint();active(palettePanel,true);
    char line[200];snprintf(line,sizeof(line),"PALETTE READY: 35 slots, 7 x 5, tile %.1f, area %.1f x %.1f, saved count %d.\r\n",tile,width,height,paletteCount());log(line);
}
