#include "../Trigger/NativeDriver.h"
namespace PhantomTrigger {
RuntimeStatus NativeStatus() noexcept {return RuntimeStatus::WaitingForBinaryVerification;}
FireMode NativeDetectedMode() noexcept {return FireMode::Unsupported;}
DecisionStatus NativeDecisionStatus() noexcept {return DecisionStatus::Setup;}
bool NativeViewportCenter(float&,float&) noexcept {return false;}
}
