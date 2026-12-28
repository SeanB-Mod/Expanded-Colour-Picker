#pragma once
#include "eyedropper_assets.h"
#include "eyedropper_state.h"
#include "eyedropper_input.h"
static EyeSession eyeSession;
static bool eyeCtrlHeld=false,eyeShortcut=false;
static void *eyeButton=nullptr,*eyeToggle=nullptr,*eyeOverlay=nullptr,*eyeCanvas=nullptr,*eyeRegistration=nullptr;
static void *eyeTexture=nullptr,*eyeSprite=nullptr;
static HCURSOR eyeCursor=nullptr,eyePreviousCursor=nullptr;
static WNDPROC eyePreviousProc=nullptr;
static bool eyeSubclassed=false,eyeAquariumPaused=false,eyeCancelRequested=false;
using SamplingBridge=int(__cdecl*)(void*,unsigned);
static int aquariumSampling(unsigned op){
    auto mod=GetModuleHandleW(L"TPM-AquaColour.dll");
    auto f=mod?reinterpret_cast<SamplingBridge>(GetProcAddress(mod,"TPM_Aquarium_SamplingBridgeV1")):nullptr;
    return f?f(menu,op):0;
}
static bool eyeButtonsReleased(){return !(GetAsyncKeyState(VK_LBUTTON)&0x8000)&&!(GetAsyncKeyState(VK_RBUTTON)&0x8000)&&!(GetAsyncKeyState(VK_ESCAPE)&0x8000);}
static bool eyeReadPixel(unsigned& pixel){
    POINT point{};if(!GetPhysicalCursorPos(&point))return false;
    // Desktop DC samples the displayed pixel and excludes the hardware cursor.
    using SetDpi=DPI_AWARENESS_CONTEXT(WINAPI*)(DPI_AWARENESS_CONTEXT);
    auto setDpi=reinterpret_cast<SetDpi>(GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetThreadDpiAwarenessContext"));
    auto previous=setDpi?setDpi(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2):nullptr;
    HDC screen=GetDC(nullptr);COLORREF c=screen?GetPixel(screen,point.x,point.y):CLR_INVALID;
    if(screen)ReleaseDC(nullptr,screen);if(previous&&setDpi)setDpi(previous);
    if(c==CLR_INVALID)return false;pixel=static_cast<unsigned>(c);return true;
}
static bool eyeFilter(MSG* msg){
    if(!eyeSession.active()||msg->hwnd!=window)return false;
    UINT m=msg->message;bool swapped=GetSystemMetrics(SM_SWAPBUTTON)!=0;
    UINT primaryDown=swapped?WM_RBUTTONDOWN:WM_LBUTTONDOWN;
    UINT secondaryDown=swapped?WM_LBUTTONDOWN:WM_RBUTTONDOWN;
    if(m==primaryDown||m==secondaryDown||m==WM_LBUTTONDBLCLK||m==WM_RBUTTONDBLCLK)eyeSession.activity();
    if(m==primaryDown&&eyeSession.phase==EyeSession::Armed){unsigned c=0;bool valid=eyeReadPixel(c);eyeSession.sample(valid,c,GetTickCount64());if(!valid)log("EYEDROPPER: screen pixel unavailable; colour unchanged.\r\n");}
    if(m==secondaryDown||(m==WM_KEYDOWN&&msg->wParam==VK_ESCAPE))eyeSession.cancel(GetTickCount64());
    if(m==WM_INPUT){DefWindowProcW(msg->hwnd,m,msg->wParam,msg->lParam);return true;}
    return (m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST)||(m>=WM_KEYFIRST&&m<=WM_KEYLAST);
}
static LRESULT CALLBACK eyeWindowProc(HWND hwnd,UINT m,WPARAM w,LPARAM l){
    if(eyeSession.active()){
        if(m==WM_SETCURSOR){SetCursor(eyeCursor);return TRUE;}
        if(m==WM_KILLFOCUS||(m==WM_CAPTURECHANGED&&reinterpret_cast<HWND>(l)!=window))eyeCancelRequested=true;
        MSG msg{};msg.hwnd=hwnd;msg.message=m;msg.wParam=w;msg.lParam=l;
        if(eyeFilter(&msg))return 0;
    }
    return CallWindowProcW(eyePreviousProc,hwnd,m,w,l);
}
static void eyeEnd(){
    pickerTooltipsPaused=false;
    eyeRestoreInput();
    bool wasActive=eyeSession.active();eyeSession.reset();eyeCancelRequested=false;eyeShortcut=false;
    if(wasActive&&GetCapture()==window)ReleaseCapture();
    if(eyeSubclassed&&reinterpret_cast<WNDPROC>(GetWindowLongPtrW(window,GWLP_WNDPROC))==eyeWindowProc){
        SetWindowLongPtrW(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(eyePreviousProc));eyeSubclassed=false;
    }
    if(wasActive)SetCursor(eyePreviousCursor);eyePreviousCursor=nullptr;
    if(eyeOverlay&&alive(eyeOverlay))active(eyeOverlay,false);
    if(eyeToggle&&alive(eyeToggle))set(eyeToggle,"SetIsOnWithoutNotify",false);
    if(eyeAquariumPaused)aquariumSampling(2);eyeAquariumPaused=false;
}
static void eyeClose(){
    eyeEnd();
    if(eyeRegistration)call(eyeRegistration,"Unregister");eyeRegistration=nullptr;
    auto destroy=typed(klass("UnityEngine","Object"),"Destroy",1,0,"UnityEngine.Object");
    for(auto g:{eyeButton,eyeOverlay,eyeSprite,eyeTexture})if(g&&alive(g)){void* a[]={g};invoke(destroy,nullptr,a);}
    eyeButton=eyeOverlay=eyeToggle=eyeCanvas=eyeSprite=eyeTexture=nullptr;
    if(eyeCursor){DestroyCursor(eyeCursor);eyeCursor=nullptr;}
}
static void eyeSort(int order,int layer){
    if(eyeCanvas){set(eyeCanvas,"set_overrideSorting",true);set(eyeCanvas,"set_sortingLayerID",layer);set(eyeCanvas,"set_sortingOrder",order+10);}
}
static bool eyeBegin(){
    C c=currentColour();int owner=aquariumColour(0,c);
    if(owner<0||(owner==1&&aquariumSampling(1)!=1)){text(status,"Aquarium eyedropper unavailable");log("EYEDROPPER: aquarium sampling bridge unavailable; no capture started.\r\n");return false;}
    eyeAquariumPaused=owner==1;
    if(!eyeSubclassed){
        SetLastError(0);auto proc=SetWindowLongPtrW(window,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(eyeWindowProc));
        if(!proc){if(eyeAquariumPaused)aquariumSampling(2);eyeAquariumPaused=false;log("EYEDROPPER: input capture unavailable.\r\n");return false;}
        eyePreviousProc=reinterpret_cast<WNDPROC>(proc);eyeSubclassed=true;
    }
    if(!eyePauseInput()){eyeEnd();log("EYEDROPPER: Unity input pause failed; capture cancelled.\r\n");return false;}
    pickerTooltipsPaused=true;resetPickerTips();eyePreviousCursor=GetCursor();eyeSession.start();active(eyeOverlay,true);SetCapture(window);SetCursor(eyeCursor);
    log("EYEDROPPER: armed; click once, Escape/right-click cancels.\r\n");return true;
}
static void eyeUpdate(){
    if(!eyeToggle)return;
    bool ctrl=(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0;
    bool shortcut=ctrl&&!eyeCtrlHeld;eyeCtrlHeld=ctrl;
    if(!eyeSession.active()){
        bool button=boolean(call(eyeToggle,"get_isOn"));
        if(!button&&!shortcut)return;
        set(eyeToggle,"SetIsOnWithoutNotify",false);
        eyeShortcut=shortcut&&!button;
        if(!eyeBegin()){eyeShortcut=false;return;}
    }
    if(eyeShortcut&&!ctrl&&eyeSession.phase!=EyeSession::Draining){eyeSession.cancel(GetTickCount64());}
    if(GetForegroundWindow()!=window){eyeEnd();log("EYEDROPPER: cancelled on focus/capture change.\r\n");return;}
    if(eyeCancelRequested){eyeSession.cancel(GetTickCount64());eyeCancelRequested=false;log("EYEDROPPER: capture changed; waiting for release before restoring input.\r\n");}
    eyeMaintainInput();
    bool released=eyeButtonsReleased();
    if(eyeSession.phase==EyeSession::Arming&&released)eyeSession.released();
    SetCursor(eyeCursor);
    if(!eyeSession.finished(released,GetTickCount64(),integer(invoke(method(klass("UnityEngine","Time"),"get_frameCount",0),nullptr))))return;
    bool apply=eyeSession.hasSample;unsigned pixel=eyeSession.pixel;
    // Keep aquarium input paused until the sampled colour has been applied.
    if(apply&&menu&&alive(menu)&&boolean(invoke(openMethod,menu))){
        C next=currentColour();next.r=GetRValue(pixel)/255.f;next.g=GetGValue(pixel)/255.f;next.b=GetBValue(pixel)/255.f;
        int owner=aquariumColour(1,next);
        if(owner==0)applyStockColour(next);
        if(owner>=0&&!failed){paletteObserve();sync(currentColour());text(status,"");log("EYEDROPPER: one screen colour applied; picker left open.\r\n");}
        else log("EYEDROPPER: colour rejected; no stock fallback for aquarium.\r\n");
    }
    eyeEnd();
}
static void eyeAttach(){
    auto bytes=api.array_new(klass("System","Byte"),sizeof(eye_button_png));hold(bytes);memcpy(il2cpp_array_data<BYTE>(bytes),eye_button_png,sizeof(eye_button_png));
    eyeTexture=api.object_new(klass("UnityEngine","Texture2D"));hold(eyeTexture);int n=2;void* ctor[]={&n,&n};call(eyeTexture,".ctor",2,ctor);
    bool discard=true;void* load[]={eyeTexture,bytes,&discard};
    if(!boolean(invoke(typed(klass("UnityEngine","ImageConversion"),"LoadImage",3,1,"System.Byte[]"),nullptr,load))){failed=true;return;}
    // Use the texture's default filter. The v14 native setter can fault here after LoadImage.
    Rect bounds{0,0,static_cast<float>(integer(call(eyeTexture,"get_width"))),static_cast<float>(integer(call(eyeTexture,"get_height")))};V2 pivot{.5f,.5f};
    void* create[]={eyeTexture,&bounds,&pivot};eyeSprite=invoke(typed(klass("UnityEngine","Sprite"),"Create",3,0,"UnityEngine.Texture2D"),nullptr,create);hold(eyeSprite);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=eye_cursor_width;info.bmiHeader.biHeight=-eye_cursor_height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* pixels=nullptr;auto color=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
    std::vector<BYTE> maskBits(((eye_cursor_width+15)/16)*2*eye_cursor_height,0);auto mask=CreateBitmap(eye_cursor_width,eye_cursor_height,1,1,maskBits.data());
    if(color&&pixels&&mask){memcpy(pixels,eye_cursor_bgra,sizeof(eye_cursor_bgra));ICONINFO icon{};icon.fIcon=FALSE;icon.xHotspot=4;icon.yHotspot=3;icon.hbmColor=color;icon.hbmMask=mask;eyeCursor=static_cast<HCURSOR>(CreateIconIndirect(&icon));}
    if(color)DeleteObject(color);if(mask)DeleteObject(mask);if(!eyeCursor){failed=true;return;}
    eyeButton=make("Sample screen colour",transform(tab));rect(eyeButton,0,58,46,46,.5f,.5f,.5f,.5f);auto bg=image(eyeButton,buttonSprite,buttonColor);
    auto icon=make("Eyedropper icon",transform(eyeButton));rect(icon,0,0,25,26,.5f,.5f,.5f,.5f);auto graphic=image(icon,eyeSprite,{1,1,1,1},false);set(graphic,"set_type",0);set(graphic,"set_preserveAspect",true);active(icon,true);
    eyeToggle=add(eyeButton,"UnityEngine.UI","Toggle");setref(eyeToggle,"set_targetGraphic",bg);set(eyeToggle,"SetIsOnWithoutNotify",false);active(eyeButton,true);
    pickerTooltip(eyeButton,ref(menu,"_buttonAdd"),"Copy Colour",true);
    auto canvasRoot=call(drawerCanvas,"get_rootCanvas");auto parent=call(canvasRoot,"get_transform");
    eyeOverlay=make("Screen colour sampling input shield",parent);auto tr=transform(eyeOverlay);set(tr,"set_anchorMin",V2{0,0});set(tr,"set_anchorMax",V2{1,1});set(tr,"set_pivot",V2{.5f,.5f});set(tr,"set_sizeDelta",V2{0,0});set(tr,"set_anchoredPosition",V2{0,0});
    image(eyeOverlay,nullptr,{1,1,1,0});inputGroup(eyeOverlay);
    eyeCanvas=add(eyeOverlay,"UnityEngine","Canvas");add(eyeOverlay,"UnityEngine.UI","GraphicRaycaster");
    eyeRegistration=api.object_new(klass("TPS.Core.Input","GraphicRaycasters"));hold(eyeRegistration);call(eyeRegistration,".ctor");setref(eyeRegistration,"Register",eyeOverlay);
    auto registered=ref(eyeRegistration,"_raycasters");if(!registered||api.array_length(registered)!=1){failed=true;return;}
    active(eyeOverlay,false);syncSorting();log("EYEDROPPER READY: supplied button/cursor icons, one-shot screen sampling.\r\n");
}
