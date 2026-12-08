#include "../src/main/jni/System/Hooks/SpinToFlex.h"
#include "../src/main/jni/System/Hooks/CurrencyDisplay.h"
#include "../src/main/jni/Trigger/NativeProfile.h"
#include "license_gate_stub.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>

using spin_flex::Address;
using spin_flex::Method;
constexpr Address base=0x100000;
static std::vector<std::unique_ptr<unsigned char[]>> heap;
static std::unordered_map<Address,std::size_t> sizes;
static std::unordered_map<Address,void*> hooks;
static bool profileReady=false,helpersReady=false,failHook=true,failAllocation=false,badCapacity=false,badEvent=false;
static int hookCalls=0,paymentCalls=0,drawCalls=0,registrationCalls=0,closeCalls=0,revealCalls=0,recycleCalls=0,barriers=0;
static Address lastSelf=0,lastContext=0,lastVisual=0,lastList=0,currentBox=0;
static Method lastMethod=nullptr;
static Address propClass=0,listClass=0,propArrayClass=0,eventClass=0,objectArrayClass=0;
static void* readonlyObject=nullptr;
template<class T> static T Get(Address at,std::size_t offset) {T result{};std::memcpy(&result,reinterpret_cast<void*>(at+offset),sizeof(T));return result;}
template<class T> static void Put(Address at,std::size_t offset,T value) {std::memcpy(reinterpret_cast<void*>(at+offset),&value,sizeof(value));}
static Address Allocate(std::size_t size) {
    auto object=std::make_unique<unsigned char[]>(size);
    const auto address=reinterpret_cast<Address>(object.get());heap.push_back(std::move(object));return address;
}
static Address Class(const char* name,std::size_t size) {
    const auto klass=Allocate(0x500);Put(klass,0x10,reinterpret_cast<Address>(name));sizes[klass]=size;return klass;
}
static Address NewObject(Address klass) {
    if(failAllocation) return 0;
    if(readonlyObject) return reinterpret_cast<Address>(readonlyObject);
    const auto object=Allocate(sizes.at(klass));Put(object,0,klass);return object;
}
static Address NewArray(Address klass,std::uintptr_t length) {
    if(failAllocation) return 0;
    const auto array=Allocate(0x20+length*sizeof(Address));Put(array,0,klass);
    Put(array,0x18,length+(badCapacity?1:0));return array;
}
static void Barrier(Address field) {assert(field);++barriers;}
static void PropConstructor(Address self,Method method) {
    assert(!method && Get<Address>(self,0)==propClass);
    Put(self,0x60,NewObject(listClass));Put(self,0x68,NewObject(listClass));
}
static Address PropClass() {return propClass;}
static Address EventAlloc(void* placeholder,Method method) {assert(!placeholder && !method);return NewObject(eventClass);}
static void EventCreate(Address self,std::uint32_t command,int type,bool broadcast,Address payload,Method method) {
    assert(command==1090491 && type==0 && !broadcast && !method);
    const auto params=NewArray(objectArrayClass,badEvent?2:1);Put(params,0x20,payload);Put(self,0x20,params);
}
static void EventRecycle(void* placeholder,Address event,Method method) {assert(!placeholder && event && !method);++recycleCalls;}
static Address CurrentBox(void* placeholder,Method method) {assert(!placeholder && !method);return currentBox;}
static bool Executable(Address) {return false;}
static void Reveal(Address self,Address event,Method method) {
    assert(!method && Get<unsigned char>(self,0x130)==1);
    const auto params=Get<Address>(event,0x20);assert(Get<std::uint64_t>(params,0x18)==1);
    lastList=Get<Address>(params,0x20);Put(self,0x188,lastList);
    const int count=Get<int>(lastList,0x18);assert(count>=1 && count<=10);
    const auto items=Get<Address>(lastList,0x10);std::unordered_set<std::uint64_t> ids;
    for(int i=0;i<count;++i) {
        const auto prop=Get<Address>(items,0x20+i*sizeof(Address));
        assert(Get<Address>(prop,0)==propClass && Get<Address>(prop,0x60) && Get<Address>(prop,0x68));
        const auto id=Get<std::uint64_t>(prop,0x90);assert(id>=100 && id<164 && ids.insert(id).second);
        assert(Get<int>(prop,0x78)==1 && Get<unsigned>(prop,0x48)>=1 && Get<unsigned>(prop,0x48)<=3);
    }
    ++revealCalls;
}
static void OriginalRegister(Address self,Method method) {++registrationCalls;lastSelf=self;lastMethod=method;}
static void OriginalClose(Address self,Method method) {++closeCalls;lastSelf=self;lastMethod=method;}
static void OriginalPayment(Address self,Address context,Method method) {++paymentCalls;lastSelf=self;lastContext=context;lastMethod=method;}
static void OriginalDraw(Address self,int,Method method) {++drawCalls;lastSelf=self;lastMethod=method;}
static void OriginalSetReward(Address self,Address source,Address,int,int,Method method) {lastSelf=self;lastVisual=source;lastMethod=method;}
namespace PhantomTrigger::NativeProfileDetail {
bool ValidateEntrypoints(Address observed,const CodeCheck* checks,std::size_t count,const char*& failure) noexcept {
    assert(observed==base);
    if(count==5) {
        const Address expected[]{0x8F7AE8C,0x8F94B64,0x57F3C98,0x8F88A6C,0x77FA1C8};
        for(unsigned i=0;i<count;++i) assert(checks[i].rva==expected[i]);
        failure=profileReady?nullptr:"Unsupported game library build ID";return profileReady;
    }
    if(count==13) {
        const Address expected[]{0x33FE4B0,0x33FE73C,0xC330C90,0x33F0164,0x467530C,0x4591720,
            0x337C0F0,0x7749584,0x8A4E5CC,0x77496B8,0x8F7AC6C,0x8F8A92C,0x8F8AFC8};
        for(unsigned i=0;i<count;++i) assert(checks[i].rva==expected[i]);
        failure=helpersReady?nullptr:"Waiting for decoded local reward message";return helpersReady;
    }
    assert(count==1 && (checks[0].rva==0x8F8EF68 || checks[0].rva==0x8F8EB70));return false;
}
}
extern "C" int DobbyHook(void* address,void* replacement,void** original) {
    const auto rva=reinterpret_cast<Address>(address)-base;++hookCalls;
    switch(rva) {
        case 0x8F7AE8C:*original=reinterpret_cast<void*>(OriginalRegister);break;
        case 0x8F94B64:*original=reinterpret_cast<void*>(OriginalClose);break;
        case 0x57F3C98:*original=reinterpret_cast<void*>(OriginalPayment);break;
        case 0x8F88A6C:*original=reinterpret_cast<void*>(OriginalDraw);break;
        case 0x77FA1C8:*original=reinterpret_cast<void*>(OriginalSetReward);if(failHook) return -1;break;
        default:assert(false);
    }
    hooks[rva]=replacement;return 0;
}
int main(int argc,char** argv) {
    using namespace spin_flex;
    propClass=Class("Prop",0x98);listClass=Class("List`1",0x28);propArrayClass=Class("Prop[]",0x20);
    eventClass=Class("BaseEventMsg",0x28);objectArrayClass=Class("Object[]",0x20);
    const auto ctrlClass=Class("LuckyDrawController",0x208),viewClass=Class("LuckyDrawView",0x300);
    const auto ctxClass=Class("LuckyDrawPaymentContext",0xC0),boxClass=Class("LuckyBoxInfo",0xB0);
    const auto rewardClass=Class("BoxShowPropInfo",0xC0),buttonClass=Class("LuckyDrawBuyBtnView_Version2",0x1E0);
    const auto shopClass=Class("CodmShopItem",0x78),configClass=Class("ShopConfig",0x210),paymentInfoClass=Class("ShopPaymentInfo",0x130);
    const auto shop=NewObject(shopClass),shopConfig=NewObject(configClass),paymentList=NewObject(listClass);
    const auto paymentItems=NewArray(objectArrayClass,4);
    std::array<Address,4> paymentInfo{};
    for(unsigned i=0;i<paymentInfo.size();++i) {
        paymentInfo[i]=NewObject(paymentInfoClass);Put(paymentInfo[i],0x24,2);
        Put(paymentItems,0x20+i*sizeof(Address),paymentInfo[i]);
    }
    Put(paymentList,0x10,paymentItems);Put(paymentList,0x18,4);Put(shopConfig,0x208,paymentList);Put(shop,0x18,shopConfig);
    const auto controller=NewObject(ctrlClass),view=NewObject(viewClass),context=NewObject(ctxClass),button=NewObject(buttonClass);
    const auto box=NewObject(boxClass),manager=Allocate(0x50),got=NewObject(listClass),animator=Allocate(0x18);
    const auto delegate=Allocate(0x60);Put(delegate,0x20,controller);Put(context,0xB0,delegate);
    Put(controller,0xA0,view);Put(controller,0x1C8,got);Put(controller,0x130,std::uint8_t{0});
    Put(controller,0x120,animator);
    Put(view,0xF8,button);Put(button,0x1D0,context);Put(view,0x108,manager);
    const auto priceFlags=argc>1?static_cast<std::uint32_t>(std::strtoul(argv[1],nullptr,10)):0;
    Put(context,0x28,box);Put(context,0x18,30);Put(context,0x44,1);Put(context,0x34,priceFlags);
    Put(context,0x20,shop);Put(context,0x30,1);
    Put(box,0x1C,std::uint32_t{77});currentBox=box;
    const auto catalog=NewObject(listClass),catalogItems=NewArray(objectArrayClass,12),prototype=NewObject(listClass);
    Put(catalog,0x10,catalogItems);Put(catalog,0x18,12);Put(box,0x90,catalog);
    Put(prototype,0x10,NewArray(propArrayClass,0));Put(box,0x88,prototype);
    std::array<Address,12> rewards{};
    for(unsigned i=0;i<rewards.size();++i) {
        const auto reward=rewards[i]=NewObject(rewardClass);
        Put(reward,0x5C,100+i);Put(reward,0x58,std::uint32_t{1});Put(reward,0x64,std::uint32_t{1});Put(reward,0x68,std::uint32_t{3});
        Put(reward,0x98,i==0?1.:0.);Put(catalogItems,0x20+i*sizeof(Address),reward);
    }
    Put(rewards[11],0x18,std::uint8_t{1});
    std::array<std::array<unsigned char,0xC0>,12> catalogBefore{};
    for(unsigned i=0;i<rewards.size();++i) std::memcpy(catalogBefore[i].data(),reinterpret_cast<void*>(rewards[i]),0xC0);
    const Services services{NewObject,NewArray,Barrier,PropConstructor,PropClass,EventAlloc,EventCreate,EventRecycle,CurrentBox,Reveal,Executable};
    assert(!Install(base,&services) && hookCalls==0);
    profileReady=true;assert(!Install(base,&services) && hookCalls==5);
    failHook=false;assert(!Install(base,&services) && hookCalls==6);
    helpersReady=true;Services missing=services;missing.eventCreate=nullptr;
    assert(!Install(base,&missing) && hookCalls==6);
    assert(Install(base,&services) && available && hookCalls==6 && !Install(base+4096,&services));
    const auto registerView=reinterpret_cast<void(*)(Address,Method)>(hooks.at(0x8F7AE8C));
    const auto close=reinterpret_cast<void(*)(Address,Method)>(hooks.at(0x8F94B64));
    const auto payment=reinterpret_cast<void(*)(Address,Address,Method)>(hooks.at(0x57F3C98));
    const auto draw=reinterpret_cast<void(*)(Address,int,Method)>(hooks.at(0x8F88A6C));
    const auto setReward=reinterpret_cast<void(*)(Address,Address,Address,int,int,Method)>(hooks.at(0x77FA1C8));
    const Method metadata=&services;
    Publish(false);registerView(controller,metadata);assert(registrationCalls==1 && lastSelf==controller && lastMethod==metadata);
    payment(9,context,metadata);draw(controller,0,metadata);
    assert(paymentCalls==1 && drawCalls==1 && lastMethod==metadata);
    Publish(true);currency_display::Set(true,1000);currency_display::available=false;
    payment(9,context,metadata);assert(revealCalls==1 && currency_display::amount==970 && paymentCalls==1);
    assert(Get<unsigned char>(controller,0x130)==0 && recycleCalls==1 && barriers>=2);
    currency_display::available=true;
    currency_display::Publish(true,1000);assert(currency_display::amount==970);
    setReward(manager,rewards[0],0,0,0,metadata);
    assert(lastVisual!=rewards[0] && Get<unsigned char>(lastVisual,0x18)==1 && lastMethod==metadata);
    Publish(false);setReward(manager,rewards[0],0,0,0,metadata);assert(lastVisual==rewards[0]);Publish(true);
    payment(9,context,metadata);assert(revealCalls==2 && currency_display::amount==940);
    const auto second=Get<Address>(Get<Address>(lastList,0x10),0x20);assert(Get<std::uint64_t>(second,0x90)!=100);
    const auto before=revealCalls;const auto balance=currency_display::amount.load();
    failAllocation=true;payment(9,context,metadata);failAllocation=false;
    badCapacity=true;payment(9,context,metadata);badCapacity=false;
    badEvent=true;payment(9,context,metadata);badEvent=false;
    license_test::allowed=false;payment(9,context,metadata);license_test::allowed=true;
    currency_display::Set(false,balance);payment(9,context,metadata);currency_display::Set(true,balance);
    Put(animator,0x10,1);payment(9,context,metadata);Put(animator,0x10,0);
    Put(controller,0x1C0,std::uint8_t{1});payment(9,context,metadata);Put(controller,0x1C0,std::uint8_t{0});
    Put(context,0x18,-1);payment(9,context,metadata);Put(context,0x18,30);
    for(const int type:{1,3,7}) {
        Put(paymentInfo[0],0x24,type);Put(context,0x34,std::uint32_t{2});payment(9,context,metadata);
    }
    Put(paymentInfo[0],0x24,2);Put(context,0x34,priceFlags);
    Put(context,0x30,0);payment(9,context,metadata);Put(context,0x30,5);payment(9,context,metadata);Put(context,0x30,1);
    Put(context,0x20,Address{1});payment(9,context,metadata);Put(context,0x20,shop);
    Put(shop,0x18,Address{1});payment(9,context,metadata);Put(shop,0x18,shopConfig);
    Put(paymentItems,0x20,Address{1});payment(9,context,metadata);Put(paymentItems,0x20,paymentInfo[0]);
    Put(paymentList,0x18,33);payment(9,context,metadata);Put(paymentList,0x18,4);
    Put(context,0x44,11);payment(9,context,metadata);Put(context,0x44,1);
    Put(context,0x28,Address{1});payment(9,context,metadata);Put(context,0x28,box);
    Put(button,0x1D0,Address{1});payment(9,context,metadata);Put(button,0x1D0,context);
    payment(9,1,metadata);draw(1,0,metadata);
    assert(revealCalls==before && currency_display::amount==balance && paymentCalls==1 && drawCalls==1);
    currency_display::Set(true,29);payment(9,context,metadata);assert(revealCalls==before && currency_display::amount==29);
    currency_display::Set(true,5000);close(controller,metadata);assert(closeCalls==1 && lastMethod==metadata);
    Put(paymentInfo[0],0x24,1);Put(context,0x30,2);
    payment(9,context,metadata);assert(revealCalls==before+1);
    Put(paymentInfo[0],0x24,2);Put(context,0x30,1);
    Put(context,0x44,8);payment(9,context,metadata);assert(revealCalls==before+2 && Get<int>(lastList,0x18)==8);
    payment(9,context,metadata);assert(revealCalls==before+2 && paymentCalls==1);
    for(unsigned i=0;i<rewards.size();++i) assert(std::memcmp(catalogBefore[i].data(),reinterpret_cast<void*>(rewards[i]),0xC0)==0);
    Put(box,0x1C,std::uint32_t{78});Put(context,0x44,1);
    const auto legacy=NewObject(Class("LuckyDrawBuyBtnView",0x1E0));
    Put(view,0xF8,Address{0});Put(view,0xF0,legacy);Put(legacy,0x178,box);Put(legacy,0x168,20);
    Put(legacy,0x170,shop);Put(legacy,0x194,1);Put(legacy,0x184,priceFlags);Put(legacy,0x180,4);
    Put(paymentInfo[0],0x24,1);
    const auto legacyBalance=currency_display::amount.load();draw(controller,3,metadata);assert(currency_display::amount==legacyBalance);
    draw(controller,4,metadata);assert(currency_display::amount==legacyBalance-20 && drawCalls==1);
    const auto page=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    readonlyObject=mmap(nullptr,page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);assert(readonlyObject!=MAP_FAILED);
    Put(reinterpret_cast<Address>(readonlyObject),0,listClass);assert(mprotect(readonlyObject,page,PROT_READ)==0);
    const auto failureBalance=currency_display::amount.load();draw(controller,4,metadata);assert(currency_display::amount==failureBalance);
    munmap(readonlyObject,page);readonlyObject=nullptr;
    Publish(false);payment(9,context,metadata);draw(controller,4,metadata);
    assert(paymentCalls==2 && drawCalls==2);
    std::printf("Spin To Flex: price flags %u, selected CP payment, display-independent local debit/reveal, non-CP refusal, unique rewards, owned clones, native ABI, allocation failures and purchase passthrough only when off passed\n",priceFlags);
}
