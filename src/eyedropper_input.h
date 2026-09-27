#pragma once
// Included inside drawer. Own only state that this sampling session changed.
static void* eyeInputManager=nullptr;
static void* eyeDevices[2]{};
static bool eyeManagerEnabled=false;
static void eyeRestoreInput(){
    for(auto& device:eyeDevices){if(device){void* args[]={device};invoke(method(klass("UnityEngine.InputSystem","InputSystem"),"EnableDevice",1),nullptr,args);device=nullptr;}}
    if(eyeInputManager)call(eyeInputManager,"Flush");
    if(eyeInputManager&&eyeManagerEnabled)set(eyeInputManager,"set_Enabled",true);
    eyeInputManager=nullptr;eyeManagerEnabled=false;
}
static void eyeMaintainInput(){
    if(eyeInputManager){set(eyeInputManager,"set_Enabled",false);call(eyeInputManager,"Flush");}
    for(auto device:eyeDevices)if(device&&boolean(call(device,"get_enabled"))){
        bool keepSending=true;void* args[]={device,&keepSending};
        invoke(method(klass("UnityEngine.InputSystem","InputSystem"),"DisableDevice",2),nullptr,args);
        log("EYEDROPPER: input device was re-enabled; sampling pause restored.\r\n");
    }
}
static bool eyePauseInput(){
    auto app=invoke(method(klass("TPS.Core","App"),"get_Instance",0),nullptr);
    eyeInputManager=call(app,"get_InputManager");
    if(!eyeInputManager){return false;}
    hold(eyeInputManager);eyeManagerEnabled=boolean(call(eyeInputManager,"get_Enabled"));
    set(eyeInputManager,"set_Enabled",false);
    const char* names[]={"Mouse","Keyboard"};
    for(int i=0;i<2;++i){
        auto device=invoke(method(klass("UnityEngine.InputSystem",names[i]),"get_current",0),nullptr);
        if(device&&boolean(call(device,"get_enabled"))){
            eyeDevices[i]=device;hold(device);bool keepSending=true;void* args[]={device,&keepSending};
            invoke(method(klass("UnityEngine.InputSystem","InputSystem"),"DisableDevice",2),nullptr,args);
            if(boolean(call(device,"get_enabled")))failed=true;
        }
    }
    if(failed){eyeRestoreInput();return false;}
    return true;
}
