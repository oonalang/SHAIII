#include "SpinToFlex.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

namespace spin_flex {
namespace {
bool CopyName(std::string_view source,std::array<char,nameCapacity>& destination) noexcept {
    if(source.empty() || source.size()>=destination.size()) return false;
    for(const unsigned char c:source) if(c<32 || c==127) return false;
    std::copy(source.begin(),source.end(),destination.begin());return true;
}
constexpr RewardDefinition auroraRewards[]{
    {101,"Aurora badge",1,0},{102,"Prism charm",1,0},{103,"Violet trail",1,0},
    {104,"Glass emblem",1,0},{105,"Halo calling card",1,0},{106,"Aurora showcase",1,0}
};
constexpr RewardDefinition orbitRewards[]{
    {201,"Orbit badge",1,0},{202,"Lunar charm",1,0},{203,"Starlight emblem",1,0},{204,"Orbit showcase",1,0}
};
constexpr std::uint64_t auroraPrices[]{30,80,150,240,350,480};
constexpr std::uint64_t orbitPrices[]{20,50,100,180};
constexpr DrawDefinition demos[]{
    {1,"Aurora - demo",auroraRewards,std::size(auroraRewards),auroraPrices,std::size(auroraPrices)},
    {2,"Orbit - demo",orbitRewards,std::size(orbitRewards),orbitPrices,std::size(orbitPrices)}
};
}
const char* Message(Status status) noexcept {
    switch(status) {
        case Status::Ready:return "Ready";
        case Status::Disabled:return "Preview disabled. Enable Spin To Flex.";
        case Status::InvalidAmount:return "Invalid amount. Enter whole digits from 0 to 18446744073709551615.";
        case Status::InvalidDefinition:return "Invalid draw definition. Check reward IDs, weights and prices.";
        case Status::InsufficientCP:return "Insufficient preview CP. Apply a larger simulated balance.";
        case Status::Revealing:return "Reveal in progress. Wait or skip the reveal.";
        case Status::Completed:return "Draw completed. All local rewards obtained.";
        case Status::UnknownDraw:return "Unknown local draw. Select a configured catalog.";
        case Status::PriceUnavailable:return "Price schedule exhausted. Select another local draw.";
        case Status::QuoteChanged:return "Price changed. Review the next cost and try again.";
        case Status::RandomUnavailable:return "Reward selection unavailable. Try the local spin again.";
    }
    return "Invalid preview state";
}
bool ParseAmount(std::string_view text,std::uint64_t& amount) noexcept {
    if(text.empty() || text.size()>20) return false;
    std::uint64_t parsed=0;
    for(const char c:text) {
        if(c<'0' || c>'9') return false;
        const auto digit=static_cast<unsigned>(c-'0');
        if(parsed>(std::numeric_limits<std::uint64_t>::max()-digit)/10) return false;
        parsed=parsed*10+digit;
    }
    amount=parsed;return true;
}
std::array<char,21> Decimal(std::uint64_t value) noexcept {
    std::array<char,21> result{},reverse{};std::size_t count=0;
    do {reverse[count++]=static_cast<char>('0'+value%10);value/=10;} while(value);
    for(std::size_t i=0;i<count;++i) result[i]=reverse[count-i-1];
    return result;
}
PreviewSession::PreviewSession(const DrawDefinition* definitions,std::size_t count,std::uint64_t seed,
                               RandomSource random,void* context) noexcept
    :randomState_(seed?seed:1),random_(random),randomContext_(context) {
    if(!definitions || !count || count>maxDraws) return;
    drawCount_=count;catalogValid_=true;
    for(std::size_t i=0;i<count;++i) {
        const auto& definition=definitions[i];auto& draw=draws_[i];
        draw.id=definition.id;
        bool valid=definition.id && CopyName(definition.title,draw.title) && definition.rewards &&
            definition.rewardCount>0 && definition.rewardCount<=maxRewards && definition.prices &&
            definition.priceCount>=definition.rewardCount && definition.priceCount<=maxPrices;
        for(std::size_t j=0;j<i;++j) if(definitions[j].id==definition.id) catalogValid_=false;
        if(!valid) continue;
        draw.rewardCount=definition.rewardCount;draw.priceCount=definition.priceCount;
        std::uint64_t total=0;
        for(std::size_t j=0;j<draw.rewardCount;++j) {
            const auto& input=definition.rewards[j];auto& reward=draw.rewards[j];
            reward.id=input.id;reward.quantity=input.quantity;reward.weight=input.weight;
            if(!input.id || !input.quantity || !CopyName(input.name,reward.name)) valid=false;
            for(std::size_t k=0;k<j;++k) if(draw.rewards[k].id==input.id) valid=false;
            if(input.weight>std::numeric_limits<std::uint64_t>::max()-total) valid=false;
            else total+=input.weight;
        }
        std::copy_n(definition.prices,draw.priceCount,draw.prices.begin());draw.valid=valid;
    }
}
Status PreviewSession::ApplyBalance(std::string_view text) noexcept {
    std::uint64_t value=0;
    if(!ParseAmount(text,value)) return last_=Status::InvalidAmount;
    balance_=value;last_=Status::Ready;return Status::Ready;
}
Status PreviewSession::SelectDraw(std::uint64_t id) noexcept {
    if(reveal_.active) return last_=Status::Revealing;
    for(std::size_t i=0;i<drawCount_;++i) if(draws_[i].id==id) {
        if(!catalogValid_ || !draws_[i].valid) return last_=Status::InvalidDefinition;
        selected_=i;last_=Status::Ready;return Status::Ready;
    }
    return last_=Status::UnknownDraw;
}
Quote PreviewSession::CurrentQuote() const noexcept {
    Quote quote{};const auto* draw=Selected();
    if(!catalogValid_ || !draw || !draw->valid) return quote;
    quote.drawId=draw->id;quote.step=draw->progress;
    quote.hasPrice=draw->progress<draw->priceCount && draw->progress<draw->rewardCount;
    if(quote.hasPrice) quote.cost=draw->prices[draw->progress];
    quote.status=!enabled_?Status::Disabled:reveal_.active?Status::Revealing:
        draw->progress==draw->rewardCount?Status::Completed:!quote.hasPrice?Status::PriceUnavailable:Status::Ready;
    return quote;
}
Status PreviewSession::CurrentStatus() const noexcept {
    const auto quote=CurrentQuote();
    if(quote.status!=Status::Ready) return quote.status;
    if(last_!=Status::Ready && last_!=Status::Revealing) return last_;
    return balance_<quote.cost?Status::InsufficientCP:Status::Ready;
}
bool PreviewSession::Sample(std::uint64_t bound,std::uint64_t& value,std::uint64_t& state) const noexcept {
    if(!bound) return false;
    if(random_) return random_(randomContext_,bound,value) && value<bound;
    const auto threshold=(std::uint64_t{0}-bound)%bound;
    for(unsigned attempt=0;attempt<16;++attempt) {
        state^=state>>12;state^=state<<25;state^=state>>27;
        const auto candidate=state*2685821657736338717ULL;
        if(candidate>=threshold) {value=candidate%bound;return true;}
    }
    return false;
}
SpinResult PreviewSession::Fail(Status status) noexcept {
    last_=status;SpinResult result{};result.status=status;result.balance=balance_;return result;
}
SpinResult PreviewSession::Spin(const Quote& displayed) noexcept {
    const auto quote=CurrentQuote();
    if(quote.status!=Status::Ready) return Fail(quote.status);
    if(displayed.status!=Status::Ready || !displayed.hasPrice || displayed.drawId!=quote.drawId ||
        displayed.step!=quote.step || displayed.cost!=quote.cost) return Fail(Status::QuoteChanged);
    if(balance_<quote.cost) return Fail(Status::InsufficientCP);
    auto& draw=draws_[selected_];std::uint64_t total=0;std::size_t remaining=0;
    for(std::size_t i=0;i<draw.rewardCount;++i) if(!draw.Claimed(i)) {
        if(draw.rewards[i].weight>std::numeric_limits<std::uint64_t>::max()-total) return Fail(Status::InvalidDefinition);
        total+=draw.rewards[i].weight;++remaining;
    }
    if(!remaining) return Fail(Status::Completed);
    auto trial=randomState_;std::uint64_t selected=0;
    if(!Sample(total?total:remaining,selected,trial)) return Fail(Status::RandomUnavailable);
    std::size_t index=draw.rewardCount;
    for(std::size_t i=0;i<draw.rewardCount;++i) if(!draw.Claimed(i)) {
        const auto weight=total?draw.rewards[i].weight:1;
        if(selected<weight) {index=i;break;}
        selected-=weight;
    }
    if(index>=draw.rewardCount) return Fail(Status::RandomUnavailable);
    const auto rewardId=draw.rewards[index].id;
    balance_-=quote.cost;draw.claimedMask|=std::uint64_t{1}<<index;++draw.progress;
    draw.lastReward=rewardId;randomState_=trial;reveal_={true,draw.id,rewardId,0};last_=Status::Ready;
    SpinResult result{};result.status=Status::Ready;result.committed=true;result.drawId=draw.id;
    result.rewardId=rewardId;result.cost=quote.cost;result.balance=balance_;
    result.hasNextPrice=draw.progress<draw.rewardCount && draw.progress<draw.priceCount;
    if(result.hasNextPrice) result.nextPrice=draw.prices[draw.progress];
    return result;
}
void PreviewSession::Advance(float deltaTime) noexcept {
    if(!enabled_ || !reveal_.active || !std::isfinite(deltaTime) || deltaTime<=0) return;
    reveal_.elapsed=std::min(revealDuration,reveal_.elapsed+std::min(deltaTime,.25f));
    if(reveal_.elapsed>=revealDuration) reveal_.active=false;
}
Status PreviewSession::SkipReveal() noexcept {
    if(!enabled_) return last_=Status::Disabled;
    if(reveal_.active) {reveal_.elapsed=revealDuration;reveal_.active=false;}
    last_=Status::Ready;return CurrentStatus();
}
PreviewSession& Current() noexcept {
    static PreviewSession session(demos,std::size(demos),static_cast<std::uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    return session;
}
}
