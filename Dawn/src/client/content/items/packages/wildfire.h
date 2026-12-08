#pragma once

#include <array>
#include <cstdint>

namespace dawn::client::content::items::packages::wildfire {

/**
 * Thin Line, a Void legendary hand cannon. Its lane 3 natively accepts Dragonfly (same socket
 * type 92), and lane 4 is a second empty type-92 trait lane, so this base gives the transplant
 * two real trait columns without changing the weapon's element.
 */
inline constexpr std::uint32_t kBaseItemHash = 1'178'886'909U;

/** One donor plug and the base weapon's lane it spawns socketed into. */
struct Donor {
    std::uint32_t plugHash;
    std::uint8_t lane;
};

/**
 * Graviton Lance's intrinsic goes in the first trait column, Dragonfly in the second. Full Auto
 * Trigger System goes in the weapon's mod socket (lane 6) instead of a perk column, so it costs
 * no trait. The same cross-socket transplant is used for the armor intrinsics.
 */
inline constexpr std::array<Donor, 3> kDonors{{
    {0x131AF65AU, 3},       // Graviton Lance intrinsic
    {0xA9CA6B03U, 4},       // Dragonfly
    {4'267'945'040U, 6},    // Full Auto Trigger System (mod socket)
}};

} // namespace dawn::client::content::items::packages::wildfire
