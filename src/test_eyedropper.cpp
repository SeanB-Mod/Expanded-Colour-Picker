#include "common.h"
#include "eyedropper_state.h"
#include <cassert>
#include <cstdio>
static EyeSession eyeSession;static HWND window=(HWND)1;static bool swapped=false,valid=true;static unsigned sample=0x332211;static int reads=0,rawCleanups=0;static ULONGLONG now=100;
static int fakeMetrics(int){return swapped;}
static ULONGLONG fakeTime(){return now;}
static LRESULT fakeDef(HWND,UINT,WPARAM,LPARAM){++rawCleanups;return 0;}
#define GetSystemMetrics fakeMetrics
#define GetTickCount64 fakeTime
#define DefWindowProcW fakeDef
static bool eyeReadPixel(unsigned& p){++reads;p=sample;return valid;}
static void log(const char*){}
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

int main(){
 MSG m{};m.hwnd=window;m.message=WM_LBUTTONDOWN;
 assert(!eyeFilter(&m));eyeSession.start();assert(eyeFilter(&m)&&reads==0);
 eyeSession.released();assert(eyeFilter(&m)&&reads==1&&eyeSession.hasSample&&eyeSession.pixel==sample);
 sample=0xFFFFFF;assert(eyeFilter(&m)&&reads==1&&eyeSession.pixel==0x332211);
 now=200;assert(!eyeSession.finished(false,now,10));
 // Long hold cannot consume the release drain; first release always starts it.
 assert(!eyeSession.finished(false,2000,100));assert(!eyeSession.finished(true,2001,101));
 assert(!eyeSession.finished(true,2200,101));assert(!eyeSession.finished(true,2200,102));assert(eyeSession.finished(true,2200,103));
 // A second click during draining restarts the quiet period without resampling.
 m.message=WM_LBUTTONDOWN;assert(eyeFilter(&m)&&reads==1);assert(!eyeSession.finished(true,2201,104));
 assert(!eyeSession.finished(true,2300,106));assert(eyeSession.finished(true,2321,106));
 assert(GetRValue(eyeSession.pixel)==17&&GetGValue(eyeSession.pixel)==34&&GetBValue(eyeSession.pixel)==51);
 eyeSession.reset();eyeSession.start();eyeSession.released();m.message=WM_KEYDOWN;m.wParam=VK_ESCAPE;assert(eyeFilter(&m)&&!eyeSession.hasSample);
 eyeSession.reset();eyeSession.start();eyeSession.released();m.message=WM_RBUTTONDOWN;assert(eyeFilter(&m)&&!eyeSession.hasSample&&reads==1);
 eyeSession.reset();eyeSession.start();eyeSession.released();swapped=true;m.message=WM_RBUTTONDOWN;assert(eyeFilter(&m)&&reads==2);
 eyeSession.reset();eyeSession.start();eyeSession.released();valid=false;assert(eyeFilter(&m)&&!eyeSession.hasSample);
 m.message=WM_INPUT;assert(eyeFilter(&m)&&rawCleanups==1);
 m.hwnd=(HWND)2;assert(!eyeFilter(&m)&&rawCleanups==1);
 eyeSession.reset();assert(!eyeSession.active());
 puts("PASS: activation click excluded, one sample only, correct RGB bytes, wait for release, Escape/right-click cancellation, swapped mouse, read failure, raw-input cleanup and other-window isolation.");
}
