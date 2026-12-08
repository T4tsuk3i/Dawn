#pragma once

#include <array>
#include <span>
#include <string_view>
#include "../../state/activity/forced/definition.h"
#include "../../state/activity/forced/prelaunch_profile.h"
#include "../../state/activity/strike_variants.h"
#include "../../state/build_data/activities/activity_catalog.h"

namespace dawn::client::activity::mission_launch {
namespace openings {
namespace forced = state::activity::forced;

struct Mission {
    const char* title;
    const char* location;
    const char* description;
    unsigned campaign;
    std::uint16_t activity;
    std::uint32_t investmentHash;
    forced::ForcedDestination destination;
    /** Campaign position shown in the launcher; zero derives the legacy numbering. */
    unsigned number{};
    /**
     * Launches the installed public activity directly, without a forced destination. Used for
     * campaign missions whose scenario and opening are native and whose package has not yet been
     * pinned to a reconstructed forced-destination profile.
     */
    bool native{};
};

// Measured successful Omega arrival: references/omega-native-success-20260827-155532.log.
inline constexpr auto kOmegaOpening = [] {
    forced::ForcedDestination value{};
    constexpr std::string_view name = "mission_scot";
    for (std::size_t i = 0; i < name.size(); ++i) { value.packageName[i] = name[i]; }
    value.packageNameLength = static_cast<std::uint8_t>(name.size());
    value.bubble = 15; value.sliceSet = 120; value.spawnSetHash = 0x4AB3287AU;
    value.hasBubble = value.hasSliceSet = value.hasSpawnSetHash = value.enabled = true;
    return value;
}();

inline constexpr std::array<Mission, 28> kMissions{{
    {"Homecoming", "THE LAST CITY", "Return to the Tower as the Red Legion attacks the Last City.", 0, 266, 0x62D85FB3U, forced::profiles::kTowerfallOpening, 1},
    {"Gateway", "MERCURY", "Follow Ikora to Mercury and begin the search for Osiris.", 1, 292, 0x5A2E3FF4U, forced::profiles::kGatewayOpening},
    {"A Deadly Trial", "EUROPEAN DEAD ZONE", "Track a lead through the EDZ in search of a way into the Infinite Forest.", 1, 293, 0x87D9CA16U, forced::profiles::kDeadlyTrialOpening},
    {"Beyond Infinity", "MERCURY", "Enter the Infinite Forest and explore the Vex simulations.", 1, 294, 0x3E9433BDU, forced::profiles::kBeyondInfinityOpening},
    {"Deep Storage", "IO", "Search the Vex network on Io for the information you need.", 1, 295, 0x550500EEU, forced::profiles::kDeepStorageOpening},
    {"Tree of Probabilities", "MERCURY", "Follow the trail through the shifting paths of the Infinite Forest.", 1, 296, 0x3BBB85F8U, forced::profiles::kMissionPactOpening},
    {"Hijacked", "NESSUS", "Find a Vex mind on Nessus to help locate Panoptes.", 1, 297, 0x83211FEDU, forced::profiles::kHijackedOpening},
    {"A Garden World", "MERCURY", "Return to the Simulant Past and defeat Dendron, Root Mind. Scan the algorithm to locate Panoptes.", 1, 298, 0x4C36870FU, forced::profiles::kMissionBondOpening},
    {"Omega", "MERCURY", "Return to the Infinite Forest and confront Panoptes with Osiris.", 1, 299, 0x87AC2003U, kOmegaOpening},
    {"Tree of Probabilities", "MERCURY", "Pursue Valus Thuun through the Infinite Forest.", 2, 230, 0x9FFC7326U, forced::profiles::kStrikePactOpening},
    {"A Garden World", "MERCURY", "Climb the spire and defeat Dendron, Root Mind.", 2, 229, 0x99BDAB3DU, forced::profiles::kStrikeBondOpening},
    {"1AU", "THE ALMIGHTY", "Board the Almighty and disable its weapon before it destroys the Sun.", 0, 281, 0x38F926B2U, forced::profiles::kOneAuOpening, 16},
    {"Exodus", "THE LAST CITY", "Find Ghost, escape the City, and follow the falcon through the mountains.", 0, 288, 0xB913ED3FU, forced::profiles::kAdieuOpening, 2},
    {"A Guardian Rises", "THE COSMODROME", "Rise as a Guardian, find your Light, and survive the Fallen in the Cosmodrome.", 4, 1, 0xED5A458AU, forced::profiles::kLaunchpadOpening},
    // Red War story order. These launch the installed public activity directly; their scenario
    // is native until a reconstructed forced-destination profile is pinned for the mission.
    {"Spark", "EUROPEAN DEAD ZONE", "Follow a vision to a forgotten place.", 0, 268, 0xC83D621AU, forced::profiles::kSparkOpening, 3},
    {"Devrim Kay", "EUROPEAN DEAD ZONE", "Find Devrim Kay in Trostland and help the EDZ survivors.", 0, 267, 0x5F3C8457U, {}, 4, true},
    {"Combustion", "EUROPEAN DEAD ZONE", "Rally at the Farm and seek the Shard of the Traveler.", 0, 269, 0x7A5372B5U, {}, 5, true},
    {"Hope", "TITAN", "Contact Commander Zavala's resistance on Titan.", 0, 270, 0xC306CC98U, {}, 6, true},
    {"Riptide", "TITAN", "Travel into the New Pacific Arcology on Titan.", 0, 271, 0xBB9E35A6U, {}, 7, true},
    {"Utopia", "TITAN", "Retrieve a Golden Age CPU from the Hive on Titan.", 0, 272, 0x988F1948U, {}, 8, true},
    {"Looped", "NESSUS", "Track down Cayde-6 on Nessus.", 0, 273, 0x58DC8B41U, {}, 9, true},
    {"Six", "NESSUS", "Save Cayde-6 from the Vex.", 0, 274, 0x9D857512U, {}, 10, true},
    {"Sacrilege", "IO", "Locate Ikora Rey on Io.", 0, 275, 0x7DFCAFFCU, {}, 11, true},
    {"Fury", "IO", "Use the Warmind vault data on Io.", 0, 276, 0x88F32E08U, {}, 12, true},
    {"Payback", "EUROPEAN DEAD ZONE", "Strike back at the Red Legion in the EDZ Gulch.", 0, 278, 0xAE72EF09U, {}, 13, true},
    {"Unbroken", "EUROPEAN DEAD ZONE", "Infiltrate and fight aboard a grounded Cabal carrier.", 0, 279, 0x37F09185U, {}, 14, true},
    {"Larceny", "EUROPEAN DEAD ZONE", "Take Thumos's ship to reach the Almighty.", 0, 280, 0x4A1CA2E6U, {}, 15, true},
    {"Chosen", "THE LAST CITY", "Return to the Last City and defeat Dominus Ghaul.", 0, 282, 0x20FE51B3U, {}, 17, true},
}};

// Display numbers are campaign positions, not implementation/route indices.
// Keep those indices stable for queued launches and saved UI selection.
[[nodiscard]] constexpr unsigned mission_number(std::size_t index) noexcept {
    if(index>=kMissions.size()) return 0;
    if(kMissions[index].number!=0) return kMissions[index].number;
    if(kMissions[index].activity==266) return 1;
    if(kMissions[index].activity==288) return 2;
    if(kMissions[index].activity==281) return 16;
    if(kMissions[index].activity==1) return 1;
    unsigned ordinal{};
    for(std::size_t i=0;i<=index;++i) if(kMissions[i].campaign==kMissions[index].campaign) ++ordinal;
    return ordinal;
}
inline constexpr auto kDisplayOrder=[] {
    std::array<std::size_t,kMissions.size()> order{};
    for(std::size_t i=0;i<order.size();++i) order[i]=i;
    for(std::size_t i=1;i<order.size();++i) {
        const auto value=order[i];auto j=i;
        while(j && (kMissions[order[j-1]].campaign>kMissions[value].campaign
            || (kMissions[order[j-1]].campaign==kMissions[value].campaign
                && mission_number(order[j-1])>mission_number(value)))) {
            order[j]=order[j-1];--j;
        }
        order[j]=value;
    }
    return order;
}();

// Keep existing route indices stable. The Red War campaign is the only enabled campaign and is
// played as an ordered quest line, so the launcher lists exactly its 17 entries.
[[nodiscard]] constexpr bool listed(const Mission& mission) noexcept {
    return mission.campaign == 0;
}

/** Red War campaign order as indices into kMissions: Homecoming through Chosen. */
inline constexpr std::array<std::uint16_t, 17> kRedWarOrder{
    0, 12, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 11, 27};

/** @return Zero-based Red War quest position for a mission index, or -1 for a non-campaign row. */
[[nodiscard]] constexpr std::int32_t red_war_position(std::size_t index) noexcept {
    for (std::size_t position = 0; position < kRedWarOrder.size(); ++position) {
        if (kRedWarOrder[position] == index) { return static_cast<std::int32_t>(position); }
    }
    return -1;
}

/** @return Activity index of one Red War quest step, or zero when the step is out of range. */
[[nodiscard]] constexpr std::uint16_t red_war_activity(std::int32_t step) noexcept {
    return step >= 0 && static_cast<std::size_t>(step) < kRedWarOrder.size()
        ? kMissions[kRedWarOrder[static_cast<std::size_t>(step)]].activity : 0;
}

/** @return Title of one Red War quest step, or an empty string when out of range. */
[[nodiscard]] constexpr const char* red_war_title(std::int32_t step) noexcept {
    return step >= 0 && static_cast<std::size_t>(step) < kRedWarOrder.size()
        ? kMissions[kRedWarOrder[static_cast<std::size_t>(step)]].title : "";
}

struct Route {
    std::uint16_t transport{0xFFFF};
    forced::ForcedDestination destination{};
    [[nodiscard]] constexpr bool valid() const noexcept { return transport != 0xFFFF; }
};

// Select the exact installed public activity. Similar names include heroic and playlist variants.
// Keep the activity identity intact so Destiny derives its own mission/strike presentation.
[[nodiscard]] inline Route resolve(std::size_t mission,
    std::span<const state::build_data::activities::Definition> rows,
    state::activity::strikes::Difficulty difficulty = state::activity::strikes::Difficulty::standard) noexcept {
    if (mission >= kMissions.size()) { return {}; }
    const auto& selected = kMissions[mission];
    auto index = selected.activity;
    auto hash = selected.investmentHash;
    if (difficulty != state::activity::strikes::Difficulty::standard) {
        if (selected.campaign != 2) { return {}; }
        const auto* variant = state::activity::strikes::find(
            {selected.destination.packageName.data(), selected.destination.packageNameLength}, difficulty);
        if (!variant) { return {}; }
        index = variant->activity; hash = variant->hash;
    }
    if (selected.native) {
        // The installed activity owns its opening. Only the identity is pinned here; a later
        // reconstruction replaces this with a measured forced destination.
        if (rows.size() <= index || rows[index].index != index || rows[index].hash != hash) {
            return {};
        }
        return {index, {}};
    }
    if (rows.size() <= index || rows[index].index != index || rows[index].hash != hash
        || rows[index].name() != std::string_view(selected.destination.packageName.data(),
            selected.destination.packageNameLength)) { return {}; }
    return {index, selected.destination};
}
} // namespace openings
} // namespace dawn::client::activity::mission_launch
