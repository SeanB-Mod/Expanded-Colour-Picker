#pragma once
#include <cstdint>
#include <cstddef>
// Bounded owned GC handles; target pointers are resolved afresh on each poll.
template<std::size_t N> struct PickerCache {
    std::uintptr_t handles[N]{};
    std::size_t count=0;
    template<class Target,class Root> bool add(void* object,Target target,Root root){
        if(!object)return false;
        for(std::size_t i=0;i<count;++i)if(target(handles[i])==object)return true;
        if(count==N)return false;
        auto handle=root(object);if(!handle)return false;
        handles[count++]=handle;return true;
    }
    template<class Target,class Live,class Release,class Visit>
    void poll(Target target,Live live,Release release,Visit visit){
        std::size_t i=0;
        while(i<count){
            void* object=target(handles[i]);
            if(!object||!live(object)){
                release(handles[i]);handles[i]=handles[--count];handles[count]=0;
            }else{visit(object);++i;}
        }
    }
    template<class Release> void clear(Release release){
        while(count){release(handles[--count]);handles[count]=0;}
    }
};
