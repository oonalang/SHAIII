#include "../src/main/jni/System/Hooks/CurrencyDisplay.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <sys/mman.h>
#include <unistd.h>

using Address=currency_display::Address;
using Method=const void*;
constexpr Address base=0x100000;
static std::unordered_map<Address,void*> hooks;
static int hookCalls=0,formatCalls=0,allocations=0;
static bool verified=false,allocationFailure=false,failSecond=true,badLength=false;
static void* protectedString=nullptr;
static Address lastObject=0;
static Method lastMethod=nullptr;
static std::string nativeTotal="120",nativeBalance="120";
static std::array<unsigned char,0x14+21*2> replacement{};
static void* OriginalTotal(Address object,Method method) {
    ++formatCalls;lastObject=object;lastMethod=method;return &nativeTotal;
}
static void* OriginalBalance(Address object,Method method) {
    ++formatCalls;lastObject=object;lastMethod=method;return &nativeBalance;
}
static void* CreateString(void* placeholder,int length,const void* metadata) {
    assert(!placeholder && !metadata && length>=1 && length<=20);
    ++allocations;
    if(allocationFailure) return nullptr;
    if(protectedString) return protectedString;
    replacement.fill(0);const auto actual=length+(badLength?1:0);
    std::memcpy(replacement.data()+0x10,&actual,sizeof(actual));return replacement.data();
}
static std::string ReplacementText() {
    int length=0;std::memcpy(&length,replacement.data()+0x10,4);
    std::string result;
    for(int i=0;i<length;++i) result.push_back(static_cast<char>(replacement[0x14+i*2]));
    return result;
}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(Address,const CodeCheck* checks,std::size_t count,const char*& failure) noexcept {
    assert(count==4 && checks[0].rva==0x5BA329C && checks[1].rva==0x5BA3824 &&
        checks[2].rva==0x51B8078 && checks[3].rva==0x34197C0);
    const unsigned char total[]{0xfe,0x0f,0x1b,0xf8,0xfa,0x67,0x01,0xa9,0xf8,0x5f,0x02,0xa9,0xf6,0x57,0x03,0xa9};
    const unsigned char balance[]{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xd4,0xc7,0x04,0x90,0xf3,0x03,0x00,0xaa};
    assert(std::memcmp(checks[0].expected.data(),total,16)==0 && std::memcmp(checks[1].expected.data(),balance,16)==0);
    failure=verified?nullptr:"Waiting for game library";return verified;
}
}
extern "C" int DobbyHook(void* address,void* replacement,void** original) {
    ++hookCalls;const auto rva=reinterpret_cast<Address>(address)-base;
    assert(rva==0x5BA329C || rva==0x5BA3824);
    *original=rva==0x5BA329C?reinterpret_cast<void*>(OriginalTotal):reinterpret_cast<void*>(OriginalBalance);
    if(rva==0x5BA3824 && failSecond) return -1;
    hooks[rva]=replacement;return 0;
}
int main() {
    using namespace currency_display;
    for(const auto value:{std::uint64_t{0},std::uint64_t{1},std::uint64_t{99999999},std::uint64_t{2147483648},
        std::uint64_t{9999999999999999999ULL},std::numeric_limits<std::uint64_t>::max()}) {
        const auto text=Decimal(value);std::uint64_t parsed=0;
        assert(Parse(text.data(),parsed) && parsed==value);
    }
    for(const char* invalid: {"","-1","+10","1.5","12M"," 12","12 ","18446744073709551616","000000000000000000000"}) {
        std::uint64_t value=123;assert(!Parse(invalid,value) && value==123);
    }
    std::uint64_t parsed=0;assert(Parse("0000012",parsed) && parsed==12 && !Parse(nullptr,parsed));
    assert(!Install(base,CreateString) && hookCalls==0);
    Publish(true,defaultAmount);assert(!Install(base,CreateString) && hookCalls==0);
    verified=true;
    assert(!Install(base) && hookCalls==0 && status==Status::StringUnavailable);
    assert(!Install(base,CreateString) && hookCalls==2 && status==Status::HookFailed);
    failSecond=false;assert(Install(base,CreateString) && hookCalls==3 && available);
    assert(Install(base,CreateString) && hookCalls==3 && !Install(base+4096,CreateString));
    auto total=reinterpret_cast<void*(*)(Address,Method)>(hooks.at(0x5BA329C));
    auto balance=reinterpret_cast<void*(*)(Address,Method)>(hooks.at(0x5BA3824));
    std::array<unsigned char,64> wallet{};wallet[0x1C]=120;
    const auto originalWallet=wallet;const auto object=reinterpret_cast<Address>(wallet.data());
    const Method method=&wallet;
    assert(total(object,method)==replacement.data() && ReplacementText()=="99999999");
    assert(lastObject==object && lastMethod==method && wallet==originalWallet);
    Publish(true,std::numeric_limits<std::uint64_t>::max());
    assert(balance(object,method)==replacement.data() && ReplacementText()=="18446744073709551615");
    Publish(true,0);assert(total(object,method)==replacement.data() && ReplacementText()=="0");
    Publish(false,999);const auto allocated=allocations;
    assert(total(object,method)==&nativeTotal && balance(object,method)==&nativeBalance && allocations==allocated);
    nativeTotal=nativeBalance="200";wallet[0x1C]=200;const auto updatedWallet=wallet;
    Publish(true,55555);assert(total(object,method)==replacement.data() && ReplacementText()=="55555");
    assert(Spend(55) && amount==55500);Publish(true,55555);assert(amount==55500);
    assert(!Spend(55501) && amount==55500);Set(true,55555);assert(amount==55555);
    assert(Spend(55555) && amount==0 && !Spend(1));Set(true,55555);
    Set(false,55555);assert(!Spend(1) && amount==55555);Set(true,55555);
    license_test::allowed=false;
    assert(total(object,method)==&nativeTotal && balance(object,method)==&nativeBalance && nativeTotal=="200");
    license_test::allowed=true;allocationFailure=true;
    assert(total(object,method)==&nativeTotal && balance(object,method)==&nativeBalance);
    allocationFailure=false;
    badLength=true;assert(total(object,method)==&nativeTotal);badLength=false;
    const auto page=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    protectedString=mmap(nullptr,page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(protectedString!=MAP_FAILED);
    const int length=5;std::memcpy(static_cast<unsigned char*>(protectedString)+0x10,&length,4);
    assert(mprotect(protectedString,page,PROT_READ)==0);
    assert(total(object,method)==&nativeTotal);
    munmap(protectedString,page);protectedString=nullptr;
    assert(total(0,method)==&nativeTotal && lastObject==0 && lastMethod==method);
    assert(wallet==updatedWallet && hooks.size()==2 && formatCalls>0);
    std::puts("CP display: full uint64 input, overflow rejection, verified display/allocator profiles, partial hook retry, ABI/metadata, null/wrong-size/read-only allocation fallback, access/disable restoration and untouched wallet passed");
}
