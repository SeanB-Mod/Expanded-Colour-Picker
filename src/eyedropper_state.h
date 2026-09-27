#pragma once
struct EyeSession {
    enum Phase {Idle,Arming,Armed,Draining} phase=Idle;
    bool quiet=false;int releaseFrame=0;unsigned long long releasedAt=0;
    bool hasSample=false;unsigned pixel=0;unsigned long long drainAt=0;
    bool active()const{return phase!=Idle;}
    void start(){quiet=false;phase=Arming;hasSample=false;pixel=0;drainAt=0;}
    void released(){if(phase==Arming)phase=Armed;}
    void sample(bool valid,unsigned color,unsigned long long now){if(phase!=Armed)return;hasSample=valid;pixel=color;phase=Draining;drainAt=now;quiet=false;}
    void cancel(unsigned long long now){if(!active())return;hasSample=false;phase=Draining;drainAt=now;}
    void activity(){quiet=false;}
    bool finished(bool released,unsigned long long now,int frame){
        if(phase!=Draining||!released){quiet=false;return false;}
        if(!quiet){quiet=true;releasedAt=now;releaseFrame=frame;return false;}
        return now-releasedAt>=120&&frame-releaseFrame>=2;
    }
    void reset(){phase=Idle;hasSample=false;}
};
