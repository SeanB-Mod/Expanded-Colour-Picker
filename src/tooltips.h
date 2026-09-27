#pragma once
struct TooltipText {void* dev;int term;int padding;};
static std::vector<void*> pickerTips;
static std::vector<void*> pickerTipOwners;
static void* arrowTip=nullptr;
static void* hoveredPickerTip=nullptr;
static ULONGLONG pickerHoverStarted=0;
static bool pickerTooltipsPaused=false;
static void tooltipText(void* tip,const char* textValue){
    if(!tip)return;auto f=field(cls(tip),"_tooltip");if(!f)return;
    TooltipText text{api.string_new(textValue),0,0};hold(text.dev);
    api.field_set_value(tip,f,&text);call(tip,"Reset");
}
static void* pickerTooltip(void* owner,void* donor,const char* fallback,bool custom=false){
    void* source=nullptr;bool sourceIsDonor=false;
    if(donor){auto found=children(donor,"TPS.Game.UI","TooltipSpawner");if(!found.empty()){source=found[0];sourceIsDonor=true;}}
    if(!source){auto found=children(menu,"TPS.Game.UI","TooltipSpawner");for(auto candidate:found)if(ref(candidate,"_prefab")){source=candidate;break;}}
    if(!source){log("TOOLTIP: native template unavailable.\r\n");return nullptr;}
    // Enabled spawner on a separate non-raycast host: native manager cannot
    // pick it through the hovered button's parent hierarchy.
    auto host=make("Picker tooltip host",call(transform(owner),"get_parent"));
    rect(host,0,0,0,0);active(host,true);
    auto tip=add(host,"TPS.Game.UI","TooltipSpawner");if(!tip)return nullptr;
    hold(tip);pickerTips.push_back(tip);
    pickerTipOwners.push_back(owner);hold(owner);
    for(auto name:{"_prefab","_prefabConsole"}){auto f=field(cls(tip),name);if(f)api.field_set_value_object(tip,f,ref(source,name));}
    // Resolve the original label, but do not reuse callbacks bound to hidden donors.
    std::string labelText;
    if(!custom&&sourceIsDonor)labelText=str(call(source,"get_DisplayName"));
    tooltipText(tip,labelText.empty()?fallback:labelText.c_str());
    auto f=field(cls(tip),"_anchorToMouse");bool anchor=false;if(f)api.field_set_value(tip,f,&anchor);
    auto anchorObject=make("Tooltip fixed anchor",transform(owner));
    rect(anchorObject,0,8,0,0,.5f,1,.5f,0);active(anchorObject,true);
    f=field(cls(tip),"_anchorTransform");if(f)api.field_set_value_object(tip,f,transform(anchorObject));
    V3 offset{0,0,0};f=field(cls(tip),"_anchorOffset");if(f)api.field_set_value(tip,f,&offset);
    return tip;
}
static void resetPickerTips(){hoveredPickerTip=nullptr;pickerHoverStarted=0;for(auto tip:pickerTips)if(tip&&alive(tip))call(tip,"Reset");}

static void destroyPickerTips(){
    resetPickerTips();auto destroy=typed(klass("UnityEngine","Object"),"Destroy",1,0,"UnityEngine.Object");
    for(auto tip:pickerTips)if(tip&&alive(tip)){void* args[]={go(tip)};invoke(destroy,nullptr,args);}
    pickerTips.clear();pickerTipOwners.clear();
}
static void updatePickerTips(){
    void* hovered=nullptr;V2 mouse{};
    // The drawer canvas is inactive when collapsed; use the always-active buttons.
    auto canvasRoot=tabCanvas?call(tabCanvas,"get_rootCanvas"):nullptr;
    if(!pickerTooltipsPaused&&GetForegroundWindow()==window&&canvasRoot){
        auto app=invoke(method(klass("TPS.Core","App"),"get_Instance",0),nullptr);
        auto input=call(app,"get_InputManager");
        auto boxed=call(input,"GetMousePosition");if(boxed)memcpy(&mouse,api.object_unbox(boxed),sizeof(mouse));
        auto camera=integer(call(canvasRoot,"get_renderMode"))==0?nullptr:call(canvasRoot,"get_worldCamera");
        auto hit=method(klass("UnityEngine","RectTransformUtility"),"RectangleContainsScreenPoint",3);
        for(size_t i=0;i<pickerTips.size();++i){auto tip=pickerTips[i];auto owner=pickerTipOwners[i];
            if(!tip||!alive(tip)||!alive(owner)||!boolean(call(owner,"get_activeInHierarchy")))continue;
            void* args[]={transform(owner),&mouse,camera};
            if(boolean(invoke(hit,nullptr,args))){hovered=tip;break;}
        }
    }
    if(hovered!=hoveredPickerTip){resetPickerTips();hoveredPickerTip=hovered;pickerHoverStarted=GetTickCount64();if(hovered)log("TOOLTIP: button hover entered.\r\n");}
    if(hovered&&GetTickCount64()-pickerHoverStarted>=250){
        // Dispatcher is slower than Unity frames; preserve a 250 ms wall-time delay.
        auto f=field(cls(hovered),"_cursorTime");float elapsed=.3f;if(f)api.field_set_value(hovered,f,&elapsed);
        V3 position{mouse.x,mouse.y,0};int controller=1;
        void* args[]={call(canvasRoot,"get_transform"),&position,&controller};call(hovered,"CursorOver",3,args);
    }

    int order=tabCanvas?integer(call(tabCanvas,"get_sortingOrder"))+20:100;
    int layer=tabCanvas?integer(call(tabCanvas,"get_sortingLayerID")):0;
    for(auto tip:pickerTips){
        if(!tip||!alive(tip))continue;
        auto instance=ref(tip,"_tooltipInstance");if(!instance||!alive(instance))continue;
        auto canvases=children(instance,"UnityEngine","Canvas");
        if(canvases.empty())canvases.push_back(add(go(instance),"UnityEngine","Canvas"));
        for(auto canvas:canvases){set(canvas,"set_overrideSorting",true);set(canvas,"set_sortingLayerID",layer);set(canvas,"set_sortingOrder",order);}
    }
}
