#include "common.h"
#include "colour.h"
#include <vector>
#include <cstring>
#include <cstddef>
#include <cassert>
#include <cstdio>
#include <limits>
using C=colour::RGBA;
#include "palette_store.h"
int main(int argc,char** argv){
 assert(argc==2);std::string arg=argv[1];std::wstring path(arg.begin(),arg.end());path+=L"\\extra-swatches-test.bin";
 DeleteFileW(path.c_str());DeleteFileW((path+L".bak").c_str());DeleteFileW((path+L".tmp").c_str());
 PaletteScope scope{1,2,123,789};std::vector<C> extra;
 for(int i=0;i<25;++i)extra.push_back({i/25.f,.3f,.8f,1});
 auto s=paletteEncode(scope,extra);assert(paletteDecode(s,scope));
 assert(!paletteDecode(s,{2,2,123,789}));assert(!paletteDecode(s,{1,3,123,789}));assert(!paletteDecode(s,{1,2,124,789}));assert(!paletteDecode(s,{1,2,123,790}));
 auto bad=s;bad.count=26;bad.checksum=paletteChecksum(bad);assert(!paletteDecode(bad,scope));
 bad=s;bad.extra[24].b=.1f;assert(!paletteDecode(bad,scope));
 bad=s;bad.extra[24].b=std::numeric_limits<float>::quiet_NaN();bad.checksum=paletteChecksum(bad);assert(!paletteDecode(bad,scope));
 PaletteSnapshot got{};assert(paletteReadFile(path,scope,got)==0);
 assert(paletteWriteFile(path,s,false));assert(paletteReadFile(path,scope,got)==1&&memcmp(&s,&got,sizeof(s))==0);
 auto newer=s;newer.extra[24]={1,0,1,1};newer.checksum=paletteChecksum(newer);
 assert(paletteWriteFile(path,newer,true));assert(paletteReadFile(path,scope,got)==1&&memcmp(&newer,&got,sizeof(got))==0);
 assert(paletteReadFile(path+L".bak",scope,got)==1&&memcmp(&s,&got,sizeof(got))==0);
 auto lock=CreateFileW(path.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);assert(lock!=INVALID_HANDLE_VALUE);
 assert(!paletteWriteFile(path,s,true));CloseHandle(lock);assert(paletteReadFile(path,scope,got)==1&&memcmp(&newer,&got,sizeof(got))==0);
 auto f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);assert(f!=INVALID_HANDLE_VALUE);DWORD written=0;assert(WriteFile(f,"bad",3,&written,nullptr));CloseHandle(f);
 assert(paletteReadFile(path,scope,got)==-1);assert(paletteReadFile(path+L".bak",scope,got)==1);
 std::vector<C> empty;auto cleared=paletteEncode(scope,empty);assert(paletteDecode(cleared,scope)&&cleared.count==0);
 assert(paletteWriteFile(path,cleared,false));assert(paletteReadFile(path,scope,got)==1&&got.count==0);
 puts("PASS: 25 extra colours round-trip; career/mode/slot/date isolation; corrupt/oversized/NaN rejection; backup recovery; failed replacement retains primary; empty palette.");
}
