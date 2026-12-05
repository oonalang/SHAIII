#include "../src/main/jni/Hacks/Feature/EspSnapshot.h"
#include "../src/main/jni/IL2CppSDKGenerator/IL2Cpp/Il2Cpp.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <thread>
#include <vector>
#include <sys/mman.h>

using Address=managed_read::Address;
template<std::size_t Size> using Block=std::array<unsigned char,Size>;
template<class T,std::size_t Size> static void Put(Block<Size>& block,std::size_t offset,T value) {
    assert(offset+sizeof(value)<=Size);std::memcpy(block.data()+offset,&value,sizeof(value));
}
template<class T> static Address At(T& value) {return reinterpret_cast<Address>(&value);}
static bool denied=false;
extern "C" long __real_syscall(long,...);
extern "C" long __wrap_syscall(long number,...) {
    if(denied) {errno=EPERM;return -1;}
    va_list args;va_start(args,number);
    if(number==SYS_write || number==SYS_read) {
        const auto descriptor=va_arg(args,int);
        auto* buffer=va_arg(args,void*);
        const auto size=va_arg(args,std::size_t);
        va_end(args);
        return __real_syscall(number,descriptor,buffer,size);
    }
    assert(number==SYS_process_vm_readv);
    const auto pid=va_arg(args,int);
    auto* local=va_arg(args,iovec*);
    const auto localCount=va_arg(args,unsigned long);
    auto* remote=va_arg(args,iovec*);
    const auto remoteCount=va_arg(args,unsigned long),flags=va_arg(args,unsigned long);
    va_end(args);
    return __real_syscall(number,pid,local,localCount,remote,remoteCount,flags);
}
struct Mapping {
    std::size_t size=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    void* data=mmap(nullptr,size*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    Mapping() {assert(data!=MAP_FAILED);}
    ~Mapping() {munmap(data,size*2);}
    Address Base() {return reinterpret_cast<Address>(data);}
};
static Block<0x900> Text(const std::u16string& value) {
    Block<0x900> object{};Put(object,0x10,static_cast<std::int32_t>(value.size()));
    std::memcpy(object.data()+0x14,value.data(),value.size()*sizeof(char16_t));return object;
}
int main() {
    Address value=42;
    Address source=1234;
    assert(managed_read::Read(At(source),0,value) && value==source);
    assert(!managed_read::Read(0,0,value) && !value);
    assert(!managed_read::Read(1,0,value) && !value);
    assert(!managed_read::Read(std::numeric_limits<Address>::max()-2,8,value));
    Mapping mapping;
    assert(mprotect(static_cast<unsigned char*>(mapping.data)+mapping.size,mapping.size,PROT_NONE)==0);
    assert(!managed_read::Read(mapping.Base()+mapping.size-2,0,value) && !value);
    assert(mprotect(mapping.data,mapping.size,PROT_NONE)==0);
    esp_snapshot::Pawn captured;
    assert(!esp_snapshot::Capture(mapping.Base(),captured));
    assert(!esp_snapshot::UnityObject(mapping.Base()));
    assert(managed_read::String(mapping.Base()).empty());
    assert(mprotect(mapping.data,mapping.size,PROT_READ|PROT_WRITE)==0);
    Block<0x638> pawn{};
    Block<0x200> info{};
    Block<0x20> transform{},list{};
    Block<0x30> items{};
    auto nickname=Text(u"SHAI player \U0001F680 \u2605 with a long nickname");
    Put(pawn,0x78,At(info));Put(pawn,0x5c8,At(info));Put(info,0x78,std::uint32_t{3});
    Put(pawn,0x550,std::uint8_t{1});Put(pawn,0x310,At(transform));Put(pawn,0x630,At(transform));
    Put(info,0x34,100.f);Put(info,0x38,150.f);Put(info,0x170,At(nickname));Put(transform,0x10,At(pawn));
    assert(esp_snapshot::Capture(At(pawn),captured) && captured.alive && captured.health==100 && captured.maxHealth==150);
    assert(esp_snapshot::UnityObject(captured.head));
    const std::string expected="SHAI player \xF0\x9F\x9A\x80 \xE2\x98\x85 with a long nickname";
    assert(esp_snapshot::Name(captured)==expected);
    auto* string=reinterpret_cast<Il2CppString*>(nickname.data());
    const char* retained=string->CString();
    std::vector<std::string> churn(1000,std::string(200,'x'));
    assert(std::string(retained)==expected);
    std::thread other([&] {auto otherText=Text(u"Another thread");assert(std::string(reinterpret_cast<Il2CppString*>(otherText.data())->CString())=="Another thread");});
    other.join();assert(std::string(retained)==expected);
    const auto wide=std::wstring(string->WCString());assert(wide.find(L"SHAI player")==0);
    auto malformed=Text(std::u16string{char16_t{0xd800},u'A',char16_t{0xdc00}});
    assert(managed_read::String(At(malformed))=="\xEF\xBF\xBD" "A" "\xEF\xBF\xBD");
    Put(malformed,0x10,std::int32_t{-1});assert(managed_read::String(At(malformed)).empty());
    Put(malformed,0x10,std::int32_t{1025});assert(managed_read::String(At(malformed)).empty());
    Put(info,0x38,0.f);assert(!esp_snapshot::Capture(At(pawn),captured));
    Put(info,0x38,std::numeric_limits<float>::infinity());assert(!esp_snapshot::Capture(At(pawn),captured));
    Put(info,0x38,100.f);Put(info,0x34,std::numeric_limits<float>::quiet_NaN());assert(!esp_snapshot::Capture(At(pawn),captured));
    Put(info,0x34,200.f);assert(esp_snapshot::Capture(At(pawn),captured) && captured.health==100);
    Put(info,0x34,-1.f);assert(esp_snapshot::Capture(At(pawn),captured) && !captured.alive && captured.health==0);
    Put(info,0x34,100.f);Put(pawn,0x550,std::uint8_t{0});assert(esp_snapshot::Capture(At(pawn),captured) && !captured.alive);
    Put(pawn,0x550,std::uint8_t{1});Put(transform,0x10,Address{0});assert(!esp_snapshot::UnityObject(At(transform)));
    Block<0x680> armorInfo{};
    Put(armorInfo,0x608,std::int32_t{120});Put(armorInfo,0x60C,std::int32_t{150});Put(pawn,0x5C8,At(armorInfo));
    assert(esp_snapshot::Capture(At(pawn),captured,true) && captured.armor==120 && captured.maxArmor==150);
    assert(esp_snapshot::Capture(At(pawn),captured) && captured.armor==0 && captured.maxArmor==0);
    Put(armorInfo,0x608,std::int32_t{200});assert(esp_snapshot::Capture(At(pawn),captured,true) && captured.armor==150);
    Put(armorInfo,0x60C,std::int32_t{0});assert(esp_snapshot::Capture(At(pawn),captured,true) && captured.maxArmor==0);
    Put(pawn,0x5C8,Address{1});assert(esp_snapshot::Capture(At(pawn),captured,true) && captured.maxArmor==0);
    Put(pawn,0x5C8,At(info));
    managed_read::ListSnapshot<> snapshot;
    Put(list,0x10,At(items));Put(list,0x18,std::int32_t{2});Put(items,0x18,std::uint64_t{2});
    Put(items,0x20,At(pawn));Put(items,0x28,Address{1});
    assert(snapshot.Capture(At(list)) && snapshot.count==2 && snapshot.entries[0]==At(pawn));
    Put(items,0x20,Address{0});assert(snapshot.entries[0]==At(pawn));
    assert(!esp_snapshot::Capture(snapshot.entries[1],captured));
    Put(list,0x18,std::int32_t{-1});assert(!snapshot.Capture(At(list)) && !snapshot.count);
    Put(list,0x18,std::int32_t{513});assert(!snapshot.Capture(At(list)));
    Put(list,0x18,std::int32_t{3});assert(!snapshot.Capture(At(list)));
    Put(list,0x18,std::int32_t{0});Put(list,0x10,Address{0});assert(snapshot.Capture(At(list)) && !snapshot.count);
    for(int match=0;match<1000;++match) {
        std::memcpy(mapping.data,pawn.data(),pawn.size());
        assert(esp_snapshot::Capture(mapping.Base(),captured));
        assert(mprotect(mapping.data,mapping.size,PROT_NONE)==0);
        assert(!esp_snapshot::Capture(mapping.Base(),captured));
        assert(!snapshot.Capture(mapping.Base()));
        assert(mprotect(mapping.data,mapping.size,PROT_READ|PROT_WRITE)==0);
    }
    denied=true;value=99;
    assert(!managed_read::Read(At(pawn),0,value) && !value);
    assert(!esp_snapshot::Capture(At(pawn),captured));
    assert(std::string(string->CString()).empty());
    std::puts("ESP stability: health layout, zero/invalid HP, owned Unicode names, bounded lists, protected pages, denied reads and 1000 match-lifetime cycles passed");
}
