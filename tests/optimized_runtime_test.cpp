#include "../src/main/jni/Runtime/CatalogView.h"
#include "../src/main/jni/Runtime/ManagedRead.h"
#include "../src/main/jni/Trigger/NativeInputStage.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>

struct Item {std::string name;int tier;};
int main() {
    catalog_view::Filter<Item> view;
    auto database=std::make_shared<const std::vector<Item>>(std::vector<Item>{{"Alpha",1},{"BETA",2},{"Gamma",2},{"\xe6\xad\xa6\xe5\x99\xa8",3}});
    int labels=0,classifications=0;
    const auto label=[&](const Item& item) {++labels;return item.name;};
    const auto rarity=[&](const Item& item) {++classifications;return item.tier;};
    view.Update(database,label,rarity);
    assert(labels==4 && classifications==4 && view.counts[0]==4 && view.counts[2]==2);
    assert(view.Select("",0) && view.visible.size()==4);
    const auto storage=view.rows.data();
    for(int i=0;i<1000;++i) {view.Update(database,label,rarity);assert(!view.Select("",0));}
    assert(view.rows.data()==storage && labels==4 && classifications==4);
    assert(view.Select("bEtA",0) && view.visible==std::vector<std::size_t>{1});
    assert(!view.Select("BETA",0));
    assert(view.Select("a",2) && view.visible==std::vector<std::size_t>({1,2}));
    assert(view.Select("\xe6\xad\xa6",3) && view.visible==std::vector<std::size_t>{3});
    auto previous=view.database;
    auto replacement=std::make_shared<const std::vector<Item>>(std::vector<Item>{{"Delta",4}});
    view.Update(replacement,label,rarity);
    assert(view.Select("",0) && view.visible.size()==1 && view.rows[0].label=="Delta" && previous->size()==4);
    view.Update(nullptr,label,rarity);assert(view.Select("",0) && view.visible.empty());

    using Address=managed_read::Address;
    std::array<unsigned char,0x20> list{};
    std::vector<unsigned char> entries(0x20+4096*sizeof(Address));
    const auto put=[](void* destination,std::size_t offset,const auto& value) {
        std::memcpy(static_cast<unsigned char*>(destination)+offset,&value,sizeof(value));
    };
    put(list.data(),0x10,reinterpret_cast<Address>(entries.data()));
    put(entries.data(),0x18,std::uint64_t{4096});
    for(std::size_t i=0;i<4096;++i) put(entries.data(),0x20+i*sizeof(Address),Address{i+1});
    managed_read::ListSnapshot<4096> snapshot;
    for(const std::int32_t count:{1,511,512,513,4096}) {
        put(list.data(),0x18,count);
        assert(snapshot.Capture(reinterpret_cast<Address>(list.data())) && snapshot.count==static_cast<std::size_t>(count));
        assert(snapshot.Contains(count) && !snapshot.Contains(count+1) && !snapshot.Contains(0));
    }
    put(list.data(),0x18,std::int32_t{4097});assert(!snapshot.Capture(reinterpret_cast<Address>(list.data())) && !snapshot.count);
    put(list.data(),0x18,std::int32_t{4096});put(entries.data(),0x18,std::uint64_t{4095});
    assert(!snapshot.Capture(reinterpret_cast<Address>(list.data())) && !snapshot.count);
    const auto page=static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    auto* guarded=static_cast<unsigned char*>(mmap(nullptr,page*3,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
    assert(guarded!=MAP_FAILED);
    put(guarded,0x18,std::uint64_t{1024});put(list.data(),0x10,reinterpret_cast<Address>(guarded));put(list.data(),0x18,std::int32_t{1024});
    assert(mprotect(guarded+page,page,PROT_NONE)==0);
    assert(!snapshot.Capture(reinterpret_cast<Address>(list.data())) && !snapshot.count);
    munmap(guarded,page*3);

    std::array<unsigned char,0x26> input{};
    const auto address=reinterpret_cast<Address>(input.data());
    assert(!PhantomTrigger::PhysicalFireState(address));
    for(const auto offset:{0x18,0x1a,0x1b,0x1c,0x1e,0x1f,0x20,0x24,0x25}) {
        input[offset]=1;assert(PhantomTrigger::PhysicalFireState(address));input[offset]=0;
    }
    input[0x19]=input[0x1d]=input[0x21]=input[0x22]=input[0x23]=1;
    assert(!PhantomTrigger::PhysicalFireState(address));
    assert(PhantomTrigger::PhysicalFireState(0) && PhantomTrigger::PhysicalFireState(1));
    std::puts("Optimized runtime: catalog reuse/filter invalidation, chunked list snapshots, guarded pages and manual fire detection passed");
}
