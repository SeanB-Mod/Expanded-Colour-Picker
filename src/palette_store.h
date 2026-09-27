#pragma once
struct PaletteScope {unsigned mode,slot,career;unsigned long long started;};
static bool sameScope(PaletteScope a,PaletteScope b){return a.mode==b.mode&&a.slot==b.slot&&a.career==b.career&&a.started==b.started;}
struct PaletteSnapshot {
    char magic[8];unsigned version,mode,slot,career;
    unsigned long long started;unsigned count,checksum;
    C extra[25];
};
static unsigned paletteChecksum(const PaletteSnapshot& s){
    unsigned result=2166136261u;auto bytes=reinterpret_cast<const unsigned char*>(&s);
    for(size_t i=0;i<sizeof(s);++i){if(i>=offsetof(PaletteSnapshot,checksum)&&i<offsetof(PaletteSnapshot,checksum)+sizeof(s.checksum))continue;result=(result^bytes[i])*16777619u;}
    return result;
}
static bool paletteDecode(const PaletteSnapshot& s,PaletteScope scope){
    if(memcmp(s.magic,"TPMCP35",8)||s.version!=1||s.count>25||!sameScope({s.mode,s.slot,s.career,s.started},scope)||s.checksum!=paletteChecksum(s))return false;
    for(unsigned i=0;i<s.count;++i){auto c=s.extra[i];if(!(c.r>=0&&c.r<=1&&c.g>=0&&c.g<=1&&c.b>=0&&c.b<=1&&c.a>=0&&c.a<=1))return false;}
    return true;
}
static PaletteSnapshot paletteEncode(PaletteScope scope,const std::vector<C>& extra){
    PaletteSnapshot s{};memcpy(s.magic,"TPMCP35",8);s.version=1;s.mode=scope.mode;s.slot=scope.slot;s.career=scope.career;s.started=scope.started;
    s.count=static_cast<unsigned>(extra.size());if(s.count<=25)for(unsigned i=0;i<s.count;++i)s.extra[i]=extra[i];s.checksum=paletteChecksum(s);return s;
}
static int paletteReadFile(const std::wstring& path,PaletteScope scope,PaletteSnapshot& result){
    auto f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE){auto e=GetLastError();return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?0:-1;}
    LARGE_INTEGER size{};DWORD got=0;
    bool ok=GetFileSizeEx(f,&size)&&size.QuadPart==sizeof(result)&&ReadFile(f,&result,sizeof(result),&got,nullptr)&&got==sizeof(result)&&paletteDecode(result,scope);
    CloseHandle(f);return ok?1:-1;
}
static bool paletteWriteFile(const std::wstring& path,const PaletteSnapshot& snapshot,bool primaryHealthy){
    auto temp=path+L".tmp",backup=path+L".bak";
    auto f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;DWORD wrote=0;
    bool ok=WriteFile(f,&snapshot,sizeof(snapshot),&wrote,nullptr)&&wrote==sizeof(snapshot)&&FlushFileBuffers(f);CloseHandle(f);
    if(ok&&primaryHealthy)ok=CopyFileW(path.c_str(),backup.c_str(),FALSE)!=0;
    if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    return ok;
}
