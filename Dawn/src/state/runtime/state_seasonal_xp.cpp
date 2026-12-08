#include "runtime.h"

#include <limits>

#include "../account/account_state.h"
#include "../unlocks/unlocks_runtime.h"

namespace dawn::state {
namespace {

/** Installed Season of Arrivals progression definitions. */
constexpr std::uint16_t kArtifactPowerProgression = 38;
constexpr std::uint16_t kArtifactUnlockProgression = 39;
constexpr std::uint16_t kSeasonPassProgression = 40;
constexpr std::uint16_t kSeasonHudProgression = 41;
/** XP one verified enemy death awards. */
constexpr std::int32_t kKillExperience = 250;

} // namespace

/** Adds seasonal XP and republishes the season/artifact values derived from the total. */
bool grant_seasonal_experience(std::int32_t amount) noexcept {
    if (amount <= 0) {
        return false;
    }
    const AccountState account = account_snapshot();
    const unlocks::ScopedTable state = unlocks::snapshot();
    if (account.primarySoid == 0) {
        return false;
    }
    const std::int32_t previous = state.accountProgressions[kSeasonPassProgression][0];
    if (previous > (std::numeric_limits<std::int32_t>::max)() - amount) {
        return false;
    }
    const std::int32_t total = previous + amount;
    const bool stored =
        unlocks::set_progression(unlocks::Scope::account,
                                 account.primarySoid,
                                 kSeasonPassProgression,
                                 0,
                                 total)
        && unlocks::set_progression(unlocks::Scope::account,
                                    account.primarySoid,
                                    kSeasonHudProgression,
                                    0,
                                    total % 100'000)
        && unlocks::set_progression(unlocks::Scope::account,
                                    account.primarySoid,
                                    kArtifactPowerProgression,
                                    0,
                                    total)
        && unlocks::set_progression(unlocks::Scope::account,
                                    account.primarySoid,
                                    kArtifactUnlockProgression,
                                    0,
                                    total);
    return stored;
}

/** Awards the fixed kill amount once per verified enemy death. */
bool grant_kill_experience() noexcept {
    return grant_seasonal_experience(kKillExperience);
}

/** @return Current Red War quest step, clamped to the authored campaign range. */
std::int32_t red_war_campaign_step() noexcept {
    const AccountState account = account_snapshot();
    if (account.primarySoid == 0) {
        return 0;
    }
    const unlocks::ScopedTable state = unlocks::snapshot();
    if (state.accountSoid != account.primarySoid) {
        return 0;
    }
    const std::int32_t value = state.objectiveValues[kRedWarCampaignObjectiveSlot];
    return value >= 0 && value < 17 ? value : 0;
}

/** Persists one Red War quest step. */
bool set_red_war_campaign_step(std::int32_t step) noexcept {
    const AccountState account = account_snapshot();
    if (account.primarySoid == 0 || step < 0 || step > 17) {
        return false;
    }
    return unlocks::set_objective(unlocks::Scope::account,
                                  account.primarySoid,
                                  kRedWarCampaignObjectiveSlot,
                                  step);
}

} // namespace dawn::state
