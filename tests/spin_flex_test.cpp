#include "../src/main/jni/System/Hooks/SpinToFlex.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <tuple>

using namespace spin_flex;
constexpr RewardDefinition rewards[]{{1,"Demo badge",1,0},{2,"Demo charm",2,0},{3,"Demo trail",1,0},{4,"Demo showcase",1,0}};
constexpr std::uint64_t prices[]{30,80,150,240};
constexpr DrawDefinition definitions[]{
    {17,"First demo",rewards,4,prices,4},{42,"Second demo",rewards,4,prices,4}
};
struct RandomPlan {std::uint64_t value=0;bool ok=true;std::size_t calls=0;};
static bool Deterministic(void* context,std::uint64_t,std::uint64_t& value) noexcept {
    auto& plan=*static_cast<RandomPlan*>(context);++plan.calls;value=plan.value;return plan.ok;
}
static auto State(const PreviewSession& session) {
    const auto* a=session.Draw(0);const auto* b=session.Draw(1);
    return std::make_tuple(session.Balance(),session.Enabled(),session.SelectedIndex(),session.Reveal().active,
        session.Reveal().drawId,session.Reveal().rewardId,session.Reveal().elapsed,
        a?a->progress:0,a?a->claimedMask:0,a?a->lastReward:0,b?b->progress:0,b?b->claimedMask:0);
}
static void Parsing() {
    for(const auto value:{std::uint64_t{0},std::uint64_t{500000},std::uint64_t{9999999999999999999ULL},std::numeric_limits<std::uint64_t>::max()}) {
        std::uint64_t parsed=123;assert(ParseAmount(Decimal(value).data(),parsed) && parsed==value);
    }
    for(const char* text:{"","-1","+1","1.5","1e3","12M"," 12","12 ","NaN","18446744073709551616","000000000000000000000"}) {
        std::uint64_t value=123;assert(!ParseAmount(text,value) && value==123);
    }
    std::uint64_t value=999;assert(!ParseAmount(std::string_view("12\0",3),value) && value==999);
    assert(ParseAmount("00000000000000000000",value) && value==0);
    std::puts("Amount: exact uint64 range, zero, malformed/signed/fractional/overflow input and unchanged output passed");
}
static void Transactions() {
    RandomPlan plan;PreviewSession session(definitions,2,1,Deterministic,&plan);
    assert(!session.Enabled() && session.Balance()==0 && session.Draw(0)->progress==0 && session.CurrentQuote().cost==30);
    auto before=State(session);assert(session.Spin(session.CurrentQuote()).status==Status::Disabled && State(session)==before);
    session.SetEnabled(true);assert(session.CurrentStatus()==Status::InsufficientCP);
    before=State(session);assert(session.Spin(session.CurrentQuote()).status==Status::InsufficientCP && State(session)==before && plan.calls==0);
    assert(session.ApplyBalance("500000")==Status::Ready);
    const auto firstQuote=session.CurrentQuote();auto first=session.Spin(firstQuote);
    assert(first.committed && first.cost==30 && first.balance==499970 && first.nextPrice==80 && first.rewardId==1);
    assert(session.Reveal().active && session.Draw(0)->progress==1 && session.Draw(0)->Claimed(0));
    before=State(session);assert(!session.Spin(firstQuote).committed && State(session)==before && plan.calls==1);
    assert(session.SelectDraw(42)==Status::Revealing && State(session)==before);
    session.Advance(.1f);const auto elapsed=session.Reveal().elapsed;
    session.SetEnabled(false);session.Advance(1000);assert(session.Reveal().elapsed==elapsed);
    session.SetEnabled(true);assert(session.Balance()==499970 && session.Draw(0)->progress==1);
    session.SkipReveal();session.SkipReveal();assert(session.Balance()==499970 && session.Draw(0)->progress==1);
    before=State(session);assert(session.Spin(firstQuote).status==Status::QuoteChanged && State(session)==before);
    const auto second=session.Spin(session.CurrentQuote());assert(second.committed && second.rewardId!=first.rewardId && session.Balance()==499890);
    session.Advance(std::numeric_limits<float>::quiet_NaN());session.Advance(std::numeric_limits<float>::infinity());session.Advance(-1);
    assert(session.Reveal().elapsed==0);
    for(int frame=0;frame<1000;++frame) session.Advance(1.f/120.f);
    assert(!session.Reveal().active && session.Balance()==499890 && session.Draw(0)->progress==2 && session.CurrentQuote().cost==150);
    before=State(session);assert(session.ApplyBalance("-1")==Status::InvalidAmount && State(session)==before);
    assert(session.CurrentStatus()==Status::InvalidAmount);
    assert(session.ApplyBalance("1000")==Status::Ready && session.Draw(0)->progress==2 && session.CurrentQuote().cost==150);
    assert(session.SelectDraw(42)==Status::Ready && session.CurrentQuote().cost==30 && session.Draw(1)->progress==0);
    assert(session.Spin(session.CurrentQuote()).committed && session.Balance()==970 && session.Draw(1)->progress==1);
    session.SkipReveal();assert(session.SelectDraw(17)==Status::Ready && session.Draw(0)->progress==2 && session.CurrentQuote().cost==150);
    for(int i=0;i<2;++i) {assert(session.Spin(session.CurrentQuote()).committed);session.SkipReveal();}
    assert(session.CurrentStatus()==Status::Completed && session.Draw(0)->progress==4 && session.Draw(0)->claimedMask==15);
    before=State(session);assert(session.Spin(session.CurrentQuote()).status==Status::Completed && State(session)==before);
    PreviewSession fresh(definitions,2);assert(fresh.Balance()==0 && !fresh.Reveal().active && fresh.Draw(0)->progress==0 && fresh.Draw(1)->progress==0);
    std::puts("Transactions: 500000 -> 499970 -> 499890, atomic failures, double tap, pause/resume, skip, independent catalogs, progression and completion passed");
}
static void Boundaries() {
    RandomPlan plan;PreviewSession session(definitions,2,1,Deterministic,&plan);session.SetEnabled(true);
    session.ApplyBalance("30");assert(session.Spin(session.CurrentQuote()).committed && session.Balance()==0);session.SkipReveal();
    session.ApplyBalance("18446744073709551615");
    auto quote=session.CurrentQuote();++quote.cost;const auto before=State(session);
    assert(session.Spin(quote).status==Status::QuoteChanged && State(session)==before);
    plan.ok=false;assert(session.Spin(session.CurrentQuote()).status==Status::RandomUnavailable && State(session)==before);
    plan.ok=true;plan.value=999;assert(session.Spin(session.CurrentQuote()).status==Status::RandomUnavailable && State(session)==before);
    constexpr RewardDefinition only[]{{99,"Full-width demo",1,0}};
    constexpr std::uint64_t maximumPrice[]{std::numeric_limits<std::uint64_t>::max()};
    const DrawDefinition huge[]{ {8,"Maximum price demo",only,1,maximumPrice,1} };
    PreviewSession maximum(huge,1);maximum.SetEnabled(true);maximum.ApplyBalance("18446744073709551615");
    assert(maximum.Spin(maximum.CurrentQuote()).committed && maximum.Balance()==0);
    constexpr std::uint64_t freePrice[]{0};const DrawDefinition freeDraw[]{ {9,"Free demo",only,1,freePrice,1} };
    PreviewSession free(freeDraw,1);free.SetEnabled(true);assert(free.Spin(free.CurrentQuote()).committed && free.Balance()==0);
    std::puts("Bounds: exact/full-width/free prices, forged quotes, unavailable RNG and out-of-range RNG leave no partial debit or award");
}
static void Catalogs() {
    const auto invalid=[](const DrawDefinition* input,std::size_t count) {
        PreviewSession session(input,count);session.SetEnabled(true);session.ApplyBalance("500000");const auto before=State(session);
        assert(session.CurrentQuote().status==Status::InvalidDefinition);
        assert(session.Spin(session.CurrentQuote()).status==Status::InvalidDefinition && State(session)==before);
    };
    invalid(nullptr,0);invalid(definitions,maxDraws+1);
    auto draw=definitions[0];draw.rewardCount=0;invalid(&draw,1);
    draw=definitions[0];draw.rewardCount=maxRewards+1;invalid(&draw,1);
    draw=definitions[0];draw.priceCount=3;invalid(&draw,1);
    draw=definitions[0];draw.priceCount=maxPrices+1;invalid(&draw,1);
    draw=definitions[0];draw.prices=nullptr;invalid(&draw,1);
    draw=definitions[0];draw.id=0;invalid(&draw,1);
    draw=definitions[0];draw.title="";invalid(&draw,1);
    const DrawDefinition duplicateDraws[]{definitions[0],definitions[0]};invalid(duplicateDraws,2);
    RewardDefinition duplicateRewards[]{rewards[0],rewards[0]};draw=definitions[0];draw.rewards=duplicateRewards;draw.rewardCount=2;invalid(&draw,1);
    duplicateRewards[1]=rewards[1];duplicateRewards[1].quantity=0;invalid(&draw,1);
    duplicateRewards[1]=rewards[1];duplicateRewards[1].name="";invalid(&draw,1);
    duplicateRewards[0].weight=std::numeric_limits<std::uint64_t>::max();duplicateRewards[1]=rewards[1];duplicateRewards[1].weight=1;invalid(&draw,1);
    RandomPlan plan;RewardDefinition weighted[]{ {10,"Weighted demo",1,7},{11,"Zero-weight demo",1,0},{12,"Zero-weight fallback",1,0} };
    draw=definitions[0];draw.rewards=weighted;draw.rewardCount=3;
    PreviewSession session(&draw,1,1,Deterministic,&plan);session.SetEnabled(true);session.ApplyBalance("1000");plan.value=6;
    assert(session.Spin(session.CurrentQuote()).rewardId==10);session.SkipReveal();plan.value=0;
    assert(session.Spin(session.CurrentQuote()).rewardId==11);session.SkipReveal();assert(session.Spin(session.CurrentQuote()).rewardId==12);
    std::puts("Catalogs: empty/oversize/duplicate/invalid definitions, checked weight overflow, weighted selection and zero-weight uniform fallback passed");
}
static void OwnedDefinitionsAndRandom() {
    auto owned=[] {
        std::string title="Owned local title",name="Owned local reward";
        const RewardDefinition reward[]{ {7,name,1,0} };const std::uint64_t price[]{30};
        const DrawDefinition definition[]{ {7,title,reward,1,price,1} };
        return PreviewSession(definition,1);
    }();
    const auto* copied=owned.Draw(0);assert(copied && copied->valid);
    assert(std::string_view(copied->title.data())=="Owned local title" && std::string_view(copied->rewards[0].name.data())=="Owned local reward");
    for(unsigned seed=1;seed<=100;++seed) {
        PreviewSession a(definitions,2,seed),b(definitions,2,seed);a.SetEnabled(true);b.SetEnabled(true);
        a.ApplyBalance("500000");b.ApplyBalance("500000");
        std::uint64_t mask=0;
        for(int spin=0;spin<4;++spin) {
            const auto x=a.Spin(a.CurrentQuote()),y=b.Spin(b.CurrentQuote());
            assert(x.committed && y.committed && x.rewardId==y.rewardId && !(mask&(std::uint64_t{1}<<x.rewardId)));
            mask|=std::uint64_t{1}<<x.rewardId;a.SkipReveal();b.SkipReveal();
        }
    }
    std::puts("Lifetime/RNG: copied catalog names survive source destruction; 100 seeded sessions select without duplicates deterministically");
}
int main(int argc,char** argv) {
    auto& current=Current();assert(current.Balance()==0 && !current.Enabled() && !current.Reveal().active);
    for(std::size_t i=0;i<current.DrawCount();++i) assert(current.Draw(i)->progress==0 && current.Draw(i)->claimedMask==0);
    if(argc>1 && std::strcmp(argv[1],"--fresh-process")==0) {
        std::puts("Fresh host process: zero balance, no rewards/progression and no reveal state; Android restart remains unverified");return 0;
    }
    Parsing();Transactions();Boundaries();Catalogs();OwnedDefinitionsAndRandom();
    current.SetEnabled(true);current.ApplyBalance("500000");assert(current.Spin(current.CurrentQuote()).committed);
    std::puts("Isolated Spin To Flex core acceptance matrix passed");
}
