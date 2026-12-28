#include "picker_cache.h"
#include <cassert>
#include <map>
#include <cstdio>
int main(){
    PickerCache<2> cache;std::map<std::uintptr_t,void*> objects;std::uintptr_t next=0x100000000ULL;int freed=0,visits=0;
    int a=1,b=2,c=3;bool aLive=true;
    auto root=[&](void* p){auto h=++next;objects[h]=p;return h;};
    auto target=[&](std::uintptr_t h){return objects[h];};
    auto release=[&](std::uintptr_t h){assert(objects.erase(h)==1);++freed;};
    auto live=[&](void* p){return p!=&a||aLive;};
    auto visit=[&](void*){++visits;};
    assert(!cache.add(nullptr,target,root));
    assert(cache.add(&a,target,root)&&cache.add(&a,target,root)&&cache.count==1);
    assert(cache.add(&b,target,root));assert(!cache.add(&c,target,root));
    for(int i=0;i<1000;++i)cache.poll(target,live,release,visit);
    assert(visits==2000&&freed==0);
    aLive=false;cache.poll(target,live,release,visit);assert(cache.count==1&&freed==1);
    assert(cache.add(&c,target,root));
    objects[cache.handles[0]]=nullptr;cache.poll(target,live,release,visit);assert(cache.count==1&&freed==2);
    cache.clear(release);cache.clear(release);assert(cache.count==0&&objects.empty()&&freed==3);
    assert(!cache.add(&a,target,[](void*){return std::uintptr_t(0);}));
    puts("PASS: bounded picker cache, 64-bit handles, duplicate suppression, 1000 live polls, destroyed/null targets, replacement, root failure and idempotent cleanup.");
}
