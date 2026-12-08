#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace spin_flex {
inline constexpr std::size_t maxDraws=8,maxRewards=32,maxPrices=32,nameCapacity=80;
inline constexpr float revealDuration=1.4f;
enum class Status {
    Ready,Disabled,InvalidAmount,InvalidDefinition,InsufficientCP,Revealing,Completed,
    UnknownDraw,PriceUnavailable,QuoteChanged,RandomUnavailable
};
const char* Message(Status status) noexcept;
bool ParseAmount(std::string_view text,std::uint64_t& amount) noexcept;
std::array<char,21> Decimal(std::uint64_t value) noexcept;
struct RewardDefinition {
    std::uint64_t id;
    std::string_view name;
    std::uint32_t quantity=1;
    std::uint64_t weight=0;
};
struct DrawDefinition {
    std::uint64_t id;
    std::string_view title;
    const RewardDefinition* rewards;
    std::size_t rewardCount;
    const std::uint64_t* prices;
    std::size_t priceCount;
};
struct Reward {
    std::uint64_t id=0;
    std::array<char,nameCapacity> name{};
    std::uint32_t quantity=0;
    std::uint64_t weight=0;
};
struct LocalDraw {
    std::uint64_t id=0;
    std::array<char,nameCapacity> title{};
    std::array<Reward,maxRewards> rewards{};
    std::array<std::uint64_t,maxPrices> prices{};
    std::size_t rewardCount=0,priceCount=0,progress=0;
    std::uint64_t claimedMask=0,lastReward=0;
    bool valid=false;
    bool Claimed(std::size_t index) const noexcept {
        return index<rewardCount && index<maxRewards && (claimedMask&(std::uint64_t{1}<<index))!=0;
    }
};
struct Quote {
    Status status=Status::InvalidDefinition;
    std::uint64_t drawId=0,cost=0;
    std::size_t step=0;
    bool hasPrice=false;
};
struct SpinResult {
    Status status=Status::InvalidDefinition;
    bool committed=false,hasNextPrice=false;
    std::uint64_t drawId=0,rewardId=0,cost=0,balance=0,nextPrice=0;
};
struct RevealState {
    bool active=false;
    std::uint64_t drawId=0,rewardId=0;
    float elapsed=0;
};
using RandomSource=bool(*)(void*,std::uint64_t,std::uint64_t&) noexcept;
class PreviewSession {
public:
    PreviewSession(const DrawDefinition* definitions,std::size_t count,
                   std::uint64_t seed=0xA0761D6478BD642FULL,RandomSource random=nullptr,void* context=nullptr) noexcept;
    void SetEnabled(bool enabled) noexcept {
        if(enabled_!=enabled) {enabled_=enabled;last_=Status::Ready;}
    }
    bool Enabled() const noexcept {return enabled_;}
    std::uint64_t Balance() const noexcept {return balance_;}
    std::size_t DrawCount() const noexcept {return drawCount_;}
    std::size_t SelectedIndex() const noexcept {return selected_;}
    const LocalDraw* Draw(std::size_t index) const noexcept {return index<drawCount_?&draws_[index]:nullptr;}
    const LocalDraw* Selected() const noexcept {return Draw(selected_);}
    const RevealState& Reveal() const noexcept {return reveal_;}
    Status ApplyBalance(std::string_view text) noexcept;
    Status SelectDraw(std::uint64_t id) noexcept;
    Quote CurrentQuote() const noexcept;
    Status CurrentStatus() const noexcept;
    SpinResult Spin(const Quote& quote) noexcept;
    void Advance(float deltaTime) noexcept;
    Status SkipReveal() noexcept;
private:
    std::array<LocalDraw,maxDraws> draws_{};
    std::size_t drawCount_=0,selected_=0;
    std::uint64_t balance_=0,randomState_=1;
    bool enabled_=false,catalogValid_=false;
    Status last_=Status::Ready;
    RevealState reveal_{};
    RandomSource random_=nullptr;
    void* randomContext_=nullptr;
    bool Sample(std::uint64_t bound,std::uint64_t& value,std::uint64_t& state) const noexcept;
    SpinResult Fail(Status status) noexcept;
};
PreviewSession& Current() noexcept;
}
