#include "SpinToFlex.h"
#include "CurrencyDisplay.h"
#include "../../Security/Access.h"
#include "../../Trigger/NativeProfile.h"
#include "../../Runtime/ManagedRead.h"
#include "../../IL2CppSDKGenerator/Dobby/dobby.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>

namespace spin_flex {
namespace {
using PhantomTrigger::NativeProfileDetail::CodeCheck;
using VoidMethod=void(*)(Address,Method);
using Payment=void(*)(Address,Address,Method);
using Draw=void(*)(Address,int,Method);
using SetReward=void(*)(Address,Address,Address,int,int,Method);
constexpr CodeCheck hookProfile[]{
    {"Lucky Draw registration differs",0x8F7AE8C,{0xfe,0x67,0xbc,0xa9,0xf8,0x5f,0x01,0xa9,0xf6,0x57,0x02,0xa9,0xf4,0x4f,0x03,0xa9}},
    {"Lucky Draw close differs",0x8F94B64,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x14,0x29,0x03,0xf0,0xf3,0x03,0x00,0xaa}},
    {"Lucky Draw payment differs",0x57F3C98,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xf3,0x03,0x00,0xaa,0x40,0xce,0x8d,0x52}},
    {"Lucky Draw legacy payment differs",0x8F88A6C,{0xfe,0x0f,0x1c,0xf8,0xf8,0x5f,0x01,0xa9,0xf6,0x57,0x02,0xa9,0xf4,0x4f,0x03,0xa9}},
    {"Lucky Draw reward view differs",0x77FA1C8,{0xff,0xc3,0x03,0xd1,0xea,0x4b,0x00,0xfd,0xe9,0xa3,0x09,0x6d,0xfe,0x57,0x00,0xf9}},
};
constexpr CodeCheck helperProfile[]{
    {"Managed object allocator differs",0x33FE4B0,{0xa3,0x00,0x00,0x14,0xfe,0x5f,0xbd,0xa9,0xf6,0x57,0x01,0xa9,0xf4,0x4f,0x02,0xa9}},
    {"Managed object allocation target differs",0x33FE73C,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xf3,0x03,0x00,0xaa,0x34,0x68,0xfe,0x97}},
    {"Managed array allocator differs",0xC330C90,{0x18,0x86,0x9b,0x4b,0xf9,0x1a,0x06,0xb3,0xfb,0x1a,0x06,0xb3,0x58,0x19,0xb9,0x6b}},
    {"Managed write barrier differs",0x33F0164,{0xa8,0xcc,0x05,0xf0,0x08,0x1d,0x40,0xf9,0x08,0x01,0x40,0x39,0x48,0x00,0x00,0x34}},
    {"Reward constructor differs",0x467530C,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0xf4,0x70,0x05,0xd0,0xf3,0x03,0x00,0xaa}},
    {"Reward type resolver differs",0x4591720,{0xfe,0x0f,0x1b,0xf8,0xfa,0x67,0x01,0xa9,0xf8,0x5f,0x02,0xa9,0xf6,0x57,0x03,0xa9}},
    {"Metadata initializer differs",0x337C0F0,{0xfe,0x0f,0x1c,0xf8,0xf8,0x5f,0x01,0xa9,0xf6,0x57,0x02,0xa9,0xf4,0x4f,0x03,0xa9}},
    {"Event allocator differs",0x7749584,{0xfe,0x0f,0x1e,0xf8,0xf4,0x4f,0x01,0xa9,0x13,0xeb,0x03,0xd0,0x68,0x1e,0x40,0x39}},
    {"Reward event differs",0x8A4E5CC,{0xf1,0x19,0x19,0x2e,0x11,0x0f,0x1a,0xc9,0x11,0xe0,0x5c,0xe0,0x19,0x18,0x59,0xa0}},
    {"Event recycler differs",0x77496B8,{0xfe,0x57,0xbe,0xa9,0xf4,0x4f,0x01,0xa9,0x14,0xeb,0x03,0xd0,0xf3,0x03,0x01,0xaa}},
    {"Lucky Draw catalog differs",0x8F7AC6C,{0xfe,0x4f,0xbf,0xa9,0xf3,0x29,0x03,0xb0,0x68,0x9e,0x48,0x39,0xe8,0x00,0x00,0x37}},
    {"Lucky Draw reveal differs",0x8F8A92C,{0xff,0xc3,0x01,0xd1,0xfd,0x7b,0x01,0xa9,0xfc,0x6f,0x02,0xa9,0xfa,0x67,0x03,0xa9}},
    {"Lucky Draw reward popup differs",0x8F8AFC8,{0xff,0x03,0x03,0xd1,0xfd,0x7b,0x06,0xa9,0xfc,0x6f,0x07,0xa9,0xfa,0x67,0x08,0xa9}},
};
constexpr CodeCheck animationProfile[]{
    {"Lucky Draw animation differs",0x8F8EF68,{0xa5,0xdc,0x89,0x8f,0x70,0xe6,0xe6,0x0e,0x91,0x0a,0x9f,0x4b,0x11,0x1b,0xb9,0x6b}},
};
constexpr CodeCheck refreshProfile[]{
    {"Lucky Draw reward refresh differs",0x8F8EB70,{0x06,0x18,0x0c,0x72,0x71,0x19,0x19,0x4d,0x60,0xd0,0x89,0x8f,0x75,0xdf,0x89,0x8f}},
};
std::mutex installationMutex,sessionMutex;
std::atomic<Address> activeController{0};
std::atomic_flag transaction=ATOMIC_FLAG_INIT;
Address verifiedBase=0;
Services runtime{};
VoidMethod originalRegister=nullptr,originalClose=nullptr;
Payment originalPayment=nullptr;
Draw originalDraw=nullptr;
SetReward originalSetReward=nullptr;
std::array<bool,5> installed{};
struct Win {std::uint32_t box,id,type,slot;};
std::array<Win,2048> wins{};
std::size_t winCount=0;
struct Reward {
    Win key{};
    std::uint32_t minimum=0,maximum=0,quantity=0;
    int durable=0;
    long double weight=0;
};
struct Quote {Address box=0;int cost=-1,count=0,currency=0;};
std::uint64_t randomState=static_cast<std::uint64_t>(
    std::chrono::steady_clock::now().time_since_epoch().count())|1;
std::uint64_t Random() noexcept {
    randomState^=randomState>>12;randomState^=randomState<<25;randomState^=randomState>>27;
    return randomState*2685821657736338717ULL;
}
template<class T> bool Read(Address object,std::size_t offset,T& value) noexcept {
    return managed_read::Read(object,offset,value);
}
template<class T> bool Write(Address object,std::size_t offset,const T& value) noexcept {
    return object && offset<=std::numeric_limits<Address>::max()-object &&
        managed_read::Copy(reinterpret_cast<Address>(&value),reinterpret_cast<void*>(object+offset),sizeof(value));
}
bool ClassName(Address klass,const char* expected) noexcept {
    Address name=0;
    if(!Read(klass,0x10,name)) return false;
    std::array<char,96> text{};
    const auto size=std::strlen(expected)+1;
    return size<=text.size() && managed_read::Copy(name,text.data(),size) && std::memcmp(text.data(),expected,size)==0;
}
bool ObjectName(Address object,const char* expected) noexcept {
    Address klass=0;return Read(object,0,klass) && ClassName(klass,expected);
}
bool Controller(Address object) noexcept {
    Address klass=0;if(!Read(object,0,klass)) return false;
    constexpr const char* names[]{"LuckyDrawController","LuckyDrawControllerBHT","LuckyDrawControllerGirlsFrontline",
        "LuckyDrawControllerTemplateCircle","LuckyDrawControllerTemplateOne","LuckyDrawControllerTemplateThree",
        "LuckyDrawSevenItemController"};
    for(const auto name:names) if(ClassName(klass,name)) return true;
    return false;
}
bool Won(const Win& key) noexcept {
    std::lock_guard<std::mutex> lock(sessionMutex);
    for(std::size_t i=0;i<winCount;++i) {
        const auto& win=wins[i];
        if(win.box==key.box && win.id==key.id && win.type==key.type && win.slot==key.slot) return true;
    }
    return false;
}
bool RewardData(Address source,std::uint32_t box,std::uint32_t slot,Reward& reward) noexcept {
    std::array<unsigned char,0xC0> data{};
    if(!ObjectName(source,"BoxShowPropInfo") || !managed_read::Copy(source,data.data(),data.size())) return false;
    const auto get=[&](std::size_t offset,auto& value) {std::memcpy(&value,data.data()+offset,sizeof(value));};
    reward.key.box=box;reward.key.slot=slot;
    get(0x58,reward.key.type);get(0x5C,reward.key.id);get(0x28,reward.durable);
    get(0x64,reward.minimum);get(0x68,reward.maximum);
    double probability=0;std::uint64_t published=0;
    get(0x98,probability);get(0xA0,published);
    if(!reward.key.id || !reward.key.type || reward.key.type>static_cast<std::uint32_t>(std::numeric_limits<int>::max()) ||
        reward.durable<0 || data[0x18] || Won(reward.key)) return false;
    if(!reward.minimum) reward.minimum=1;
    if(!reward.maximum) reward.maximum=reward.minimum;
    if(reward.minimum>reward.maximum || reward.maximum>1000000000) return false;
    reward.weight=std::isfinite(probability) && probability>0?static_cast<long double>(probability):static_cast<long double>(published);
    return true;
}
bool Snapshot(Address box,managed_read::ListSnapshot<64>& catalog,std::uint32_t& id) noexcept {
    Address list=0;
    return ObjectName(box,"LuckyBoxInfo") && Read(box,0x1C,id) && id && Read(box,0x90,list) &&
        catalog.Capture(list) && catalog.count && catalog.count<=64;
}
bool Select(const Quote& quote,std::array<Reward,10>& chosen) noexcept {
    managed_read::ListSnapshot<64> catalog;std::uint32_t boxId=0;
    if(quote.count<1 || quote.count>10 || !Snapshot(quote.box,catalog,boxId)) return false;
    std::array<Reward,64> candidates{};std::size_t count=0;
    for(std::size_t i=0;i<catalog.count;++i) {
        Reward reward{};
        if(RewardData(catalog.entries[i],boxId,static_cast<std::uint32_t>(i),reward)) candidates[count++]=reward;
    }
    if(count<static_cast<std::size_t>(quote.count)) return false;
    for(int selected=0;selected<quote.count;++selected) {
        long double total=0;for(std::size_t i=0;i<count;++i) total+=candidates[i].weight;
        std::size_t index=0;
        if(total>0 && std::isfinite(total)) {
            long double at=static_cast<long double>(Random()>>11)*(1.L/9007199254740992.L)*total;
            index=count-1;
            for(std::size_t i=0;i<count;++i) {at-=candidates[i].weight;if(at<0) {index=i;break;}}
        } else index=Random()%count;
        chosen[selected]=candidates[index];
        auto& result=chosen[selected];
        result.quantity=result.minimum+static_cast<std::uint32_t>(Random()%(std::uint64_t{result.maximum}-result.minimum+1));
        candidates[index]=candidates[--count];
    }
    return true;
}
bool Reference(Address object,std::size_t offset,Address value) noexcept {
    if(!Write(object,offset,value)) return false;
    runtime.barrier(object+offset);return true;
}
Address RewardList(Address box,const std::array<Reward,10>& selected,int count) {
    Address prototype=0,listClass=0,prototypeArray=0,arrayClass=0;
    if(!Read(box,0x88,prototype) || !Read(prototype,0,listClass) || !ClassName(listClass,"List`1") ||
        !Read(prototype,0x10,prototypeArray) || !Read(prototypeArray,0,arrayClass) || !arrayClass) return 0;
    const auto propClass=runtime.propClass();
    if(!ClassName(propClass,"Prop")) return 0;
    const auto list=runtime.objectNew(listClass);
    const auto array=runtime.arrayNew(arrayClass,static_cast<std::uintptr_t>(count));
    Address actualClass=0;std::uint64_t capacity=0;
    if(!list || !array || !Read(list,0,actualClass) || actualClass!=listClass ||
        !Read(array,0,actualClass) || actualClass!=arrayClass || !Read(array,0x18,capacity) || capacity!=static_cast<unsigned>(count) ||
        !Reference(list,0x10,array) || !Write(list,0x18,count) || !Write(list,0x1C,1)) return 0;
    for(int i=0;i<count;++i) {
        const auto prop=runtime.objectNew(propClass);
        if(!prop || !Read(prop,0,actualClass) || actualClass!=propClass) return 0;
        runtime.propConstructor(prop,nullptr);
        const auto& reward=selected[i];
        const std::uint64_t id=reward.key.id;
        const int type=static_cast<int>(reward.key.type);
        if(!Write(prop,0x90,id) || !Write(prop,0x78,type) || !Write(prop,0x48,reward.quantity) ||
            !Write(prop,0x38,reward.durable) || !Reference(array,0x20+i*sizeof(Address),prop)) return 0;
    }
    return list;
}
Address Event(Address list) {
    const auto event=runtime.eventAlloc(nullptr,nullptr);
    if(!ObjectName(event,"BaseEventMsg")) return 0;
    runtime.eventCreate(event,1090491,0,false,list,nullptr);
    Address params=0,payload=0;std::uint64_t length=0;
    if(!Read(event,0x20,params) || !Read(params,0x18,length) || length!=1 ||
        !Read(params,0x20,payload) || payload!=list) {
        runtime.eventRecycle(nullptr,event,nullptr);return 0;
    }
    return event;
}
bool Virtual(Address controller,std::size_t slot,Address expected,const CodeCheck& profile,Address& function,Method& method) noexcept {
    Address klass=0,metadata=0;const char* failure=nullptr;
    if(!Read(controller,0,klass) || !Read(klass,0xD0+slot*16,function) || function!=verifiedBase+expected ||
        !Read(klass,0xD8+slot*16,metadata) || !metadata || !runtime.executable(function) ||
        !PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(verifiedBase,&profile,1,failure)) return false;
    method=reinterpret_cast<Method>(metadata);return true;
}
bool PaymentCurrency(Address shop,int paymentIndex,int& currency) noexcept {
    Address config=0,list=0;
    if(!ObjectName(shop,"CodmShopItem") || !Read(shop,0x18,config) || !ObjectName(config,"ShopConfig") ||
        !Read(config,0x208,list) || paymentIndex<1) return false;
    managed_read::ListSnapshot<32> payments;
    if(!payments.Capture(list) || static_cast<std::size_t>(paymentIndex)>payments.count) return false;
    const auto info=payments.entries[static_cast<std::size_t>(paymentIndex-1)];
    return ObjectName(info,"ShopPaymentInfo") && Read(info,0x24,currency);
}
bool QuoteFromContext(Address controller,Address context,Quote& quote) noexcept {
    Address view=0,button=0,current=0,shop=0;int paymentIndex=0;
    return Controller(controller) && ObjectName(context,"LuckyDrawPaymentContext") && Read(controller,0xA0,view) &&
        Read(view,0xF8,button) && Read(button,0x1D0,current) && current==context &&
        Read(context,0x28,quote.box) && Read(context,0x18,quote.cost) &&
        Read(context,0x44,quote.count) && Read(context,0x20,shop) && Read(context,0x30,paymentIndex) &&
        PaymentCurrency(shop,paymentIndex,quote.currency);
}
bool LegacyQuote(Address controller,int index,Quote& quote) noexcept {
    Address view=0,button=0,shop=0;int paymentIndex=-1;
    if(!Controller(controller) || !Read(controller,0xA0,view)) return false;
    Address v2=0,context=0;
    if(Read(view,0xF8,v2) && v2 && Read(v2,0x1D0,context) && context && QuoteFromContext(controller,context,quote)) return true;
    return Read(view,0xF0,button) && Read(button,0x180,paymentIndex) && index==paymentIndex &&
        Read(button,0x178,quote.box) && Read(button,0x168,quote.cost) &&
        Read(button,0x194,quote.count) && Read(button,0x170,shop) && PaymentCurrency(shop,paymentIndex,quote.currency);
}
void Simulate(Address controller,const Quote& quote) {
    if(transaction.test_and_set(std::memory_order_acquire)) return;
    struct Guard {~Guard() {transaction.clear(std::memory_order_release);}} guard;
    if(!available.load(std::memory_order_acquire) || !license::Allows(license::Capability::Features) ||
        !currency_display::requested.load(std::memory_order_acquire) ||
        quote.currency!=2 || quote.cost<0 || quote.box!=runtime.currentBox(nullptr,nullptr) || !Controller(controller)) return;
    Address got=0,animator=0;int gotCount=0,version=0,animationStatus=0;
    std::uint8_t skip=0,pending=0;
    if(!Read(controller,0x120,animator) || !Read(animator,0x10,animationStatus) || animationStatus!=0 ||
        !Read(controller,0x1C8,got) || !ObjectName(got,"List`1") || !Read(got,0x18,gotCount) || gotCount<0 || gotCount>64 ||
        !Read(got,0x1C,version) || !Read(controller,0x130,skip) || !Read(controller,0x1C0,pending) || pending ||
        currency_display::amount.load(std::memory_order_relaxed)<static_cast<unsigned>(quote.cost)) return;
    std::array<Reward,10> selected{};
    if(!Select(quote,selected)) return;
    {
        std::lock_guard<std::mutex> lock(sessionMutex);
        if(winCount+static_cast<unsigned>(quote.count)>wins.size()) return;
    }
    const auto list=RewardList(quote.box,selected,quote.count);
    if(!list) return;
    const auto event=Event(list);
    if(!event) return;
    const int nextVersion=version==std::numeric_limits<int>::max()?0:version+1;
    if(!requested.load(std::memory_order_acquire) || !license::Allows(license::Capability::Features) ||
        !Write(got,0x18,0) || !Write(got,0x1C,nextVersion) || !Write(controller,0x130,std::uint8_t{1})) {
        Write(got,0x18,gotCount);Write(got,0x1C,version);Write(controller,0x130,skip);
        runtime.eventRecycle(nullptr,event,nullptr);return;
    }
    if(!currency_display::Spend(static_cast<std::uint64_t>(quote.cost))) {
        Write(got,0x18,gotCount);Write(got,0x1C,version);Write(controller,0x130,skip);
        runtime.eventRecycle(nullptr,event,nullptr);return;
    }
    {
        std::lock_guard<std::mutex> lock(sessionMutex);
        for(int i=0;i<quote.count;++i) wins[winCount++]=selected[i].key;
    }
    Address animation=0;Method animationMethod=nullptr;
    const bool animated=!skip && Virtual(controller,55,0x8F8EF68,animationProfile[0],animation,animationMethod);
    if(animated) {
        Write(controller,0x130,skip);
        reinterpret_cast<Draw>(animation)(controller,static_cast<int>(selected[0].key.slot),animationMethod);
    }
    runtime.reveal(controller,event,nullptr);
    Write(controller,0x130,skip);
    runtime.eventRecycle(nullptr,event,nullptr);
    Address refresh=0;Method refreshMethod=nullptr;
    if(!animated && Virtual(controller,53,0x8F8EB70,refreshProfile[0],refresh,refreshMethod))
        reinterpret_cast<VoidMethod>(refresh)(controller,refreshMethod);
}
void Register(Address self,Method method) {
    if(Controller(self)) activeController.store(self,std::memory_order_release);
    if(originalRegister) originalRegister(self,method);
}
void Close(Address self,Method method) {
    Address expected=self;activeController.compare_exchange_strong(expected,0,std::memory_order_acq_rel);
    if(originalClose) originalClose(self,method);
}
void PaymentStart(Address self,Address context,Method method) {
    if(!requested.load(std::memory_order_acquire)) {if(originalPayment) originalPayment(self,context,method);return;}
    Quote quote{};auto controller=activeController.load(std::memory_order_acquire);
    Address couldDraw=0,target=0;
    if(ObjectName(context,"LuckyDrawPaymentContext") && Read(context,0xB0,couldDraw) &&
        Read(couldDraw,0x20,target) && Controller(target)) controller=target;
    if(Controller(controller)) activeController.store(controller,std::memory_order_release);
    if(QuoteFromContext(controller,context,quote)) Simulate(controller,quote);
}
void GoToDraw(Address self,int index,Method method) {
    if(!requested.load(std::memory_order_acquire)) {if(originalDraw) originalDraw(self,index,method);return;}
    Quote quote{};
    if(Controller(self)) activeController.store(self,std::memory_order_release);
    if(LegacyQuote(self,index,quote)) Simulate(self,quote);
}
Address OwnedVisual(Address manager,Address source) {
    const auto controller=activeController.load(std::memory_order_acquire);
    Address view=0,expectedManager=0;
    if(!Controller(controller) || !Read(controller,0xA0,view) || !Read(view,0x108,expectedManager) || expectedManager!=manager) return source;
    const auto box=runtime.currentBox(nullptr,nullptr);
    managed_read::ListSnapshot<64> catalog;std::uint32_t boxId=0;
    if(!Snapshot(box,catalog,boxId)) return source;
    for(std::size_t i=0;i<catalog.count;++i) {
        if(catalog.entries[i]!=source) continue;
        std::uint32_t id=0,type=0;Address klass=0;
        if(!Read(source,0x5C,id) || !Read(source,0x58,type) ||
            !Won({boxId,id,type,static_cast<std::uint32_t>(i)}) || !Read(source,0,klass)) return source;
        std::array<unsigned char,0xB0> fields{};
        if(!managed_read::Copy(source+0x10,fields.data(),fields.size())) return source;
        const auto clone=runtime.objectNew(klass);
        if(!clone || !managed_read::Copy(reinterpret_cast<Address>(fields.data()),reinterpret_cast<void*>(clone+0x10),fields.size()) ||
            !Write(clone,0x18,std::uint8_t{1})) return source;
        runtime.barrier(clone+0x10);runtime.barrier(clone+0x90);
        return clone;
    }
    return source;
}
void SetRewards(Address self,Address source,Address item,int index,int style,Method method) {
    if(available.load(std::memory_order_acquire) && requested.load(std::memory_order_acquire) &&
        license::Allows(license::Capability::Features)) source=OwnedVisual(self,source);
    if(originalSetReward) originalSetReward(self,source,item,index,style,method);
}
Address ResolvePropClass() {
    Address tokenCell=0,typeCell=0,klass=0;std::uint32_t token=0;
    if(!Read(verifiedBase,0xEBE31D8,tokenCell) || !Read(tokenCell,0,token)) return 0;
    reinterpret_cast<void(*)(std::uint32_t)>(verifiedBase+0x337C0F0)(token);
    if(!Read(verifiedBase,0xE9D18A0,typeCell) || !Read(typeCell,0,klass) || !ClassName(klass,"Prop")) return 0;
    Address nameSpace=0;std::array<char,4> name{};
    return Read(klass,0x18,nameSpace) && managed_read::Copy(nameSpace,name.data(),name.size()) &&
        std::memcmp(name.data(),"msg",4)==0?klass:0;
}
bool Executable(Address address) {
    struct State {Address base,address;bool found;} state{verifiedBase,address,false};
    dl_iterate_phdr([](dl_phdr_info* info,std::size_t,void* argument) {
        auto& state=*static_cast<State*>(argument);
        if(info->dlpi_addr!=state.base || state.address<state.base) return 0;
        const auto rva=state.address-state.base;
        for(std::size_t i=0;i<info->dlpi_phnum;++i) {
            const auto& segment=info->dlpi_phdr[i];
            if(segment.p_type==PT_LOAD && (segment.p_flags&(PF_R|PF_X))==(PF_R|PF_X) &&
                rva>=segment.p_vaddr && rva-segment.p_vaddr<segment.p_memsz) {state.found=true;break;}
        }
        return 1;
    },&state);
    return state.found;
}
Services Resolve(Address base) {
    Services result{};
#ifdef __ANDROID__
    result.objectNew=reinterpret_cast<decltype(result.objectNew)>(base+0x33FE4B0);
    result.arrayNew=reinterpret_cast<decltype(result.arrayNew)>(base+0xC330C90);
    result.barrier=reinterpret_cast<decltype(result.barrier)>(base+0x33F0164);
    result.propConstructor=reinterpret_cast<decltype(result.propConstructor)>(base+0x467530C);
    result.propClass=ResolvePropClass;
    result.eventAlloc=reinterpret_cast<decltype(result.eventAlloc)>(base+0x7749584);
    result.eventCreate=reinterpret_cast<decltype(result.eventCreate)>(base+0x8A4E5CC);
    result.eventRecycle=reinterpret_cast<decltype(result.eventRecycle)>(base+0x77496B8);
    result.currentBox=reinterpret_cast<decltype(result.currentBox)>(base+0x8F7AC6C);
    result.reveal=reinterpret_cast<decltype(result.reveal)>(base+0x8F8A92C);
    result.executable=Executable;
#else
    (void)base;
#endif
    return result;
}
bool Complete(const Services& value) noexcept {
    return value.objectNew && value.arrayNew && value.barrier && value.propConstructor && value.propClass &&
        value.eventAlloc && value.eventCreate && value.eventRecycle && value.currentBox && value.reveal && value.executable;
}
}
bool Install(Address base,const Services* services) {
    std::lock_guard<std::mutex> lock(installationMutex);
    if(available.load(std::memory_order_acquire)) return base==verifiedBase;
    if(!base || !license::Allows(license::Capability::Features) || (verifiedBase && verifiedBase!=base)) return false;
    const char* failure=nullptr;
    if(!verifiedBase) {
        if(!PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,hookProfile,std::size(hookProfile),failure)) return false;
        verifiedBase=base;
    }
    void* replacements[]{reinterpret_cast<void*>(Register),reinterpret_cast<void*>(Close),
        reinterpret_cast<void*>(PaymentStart),reinterpret_cast<void*>(GoToDraw),reinterpret_cast<void*>(SetRewards)};
    void** originals[]{reinterpret_cast<void**>(&originalRegister),reinterpret_cast<void**>(&originalClose),
        reinterpret_cast<void**>(&originalPayment),reinterpret_cast<void**>(&originalDraw),reinterpret_cast<void**>(&originalSetReward)};
    for(std::size_t i=0;i<installed.size();++i) {
        if(!installed[i]) installed[i]=DobbyHook(reinterpret_cast<void*>(base+hookProfile[i].rva),replacements[i],originals[i])==0 && *originals[i];
    }
    if(!std::all_of(installed.begin(),installed.end(),[](bool value) {return value;}) ||
        !PhantomTrigger::NativeProfileDetail::ValidateEntrypoints(base,helperProfile,std::size(helperProfile),failure)) return false;
    const auto resolved=services?*services:Resolve(base);
    if(!Complete(resolved)) return false;
    runtime=resolved;available.store(true,std::memory_order_release);return true;
}
}
