#pragma once

#include <array>
#include <cstdint>

namespace dawn::client::content::items::packages::armor_solstice {

/**
 * The default Hunter's own equipped helmet, read directly from a live account's
 * `character_items` table (not guessed): definition_hash 4070132608 at location=0 (equipped),
 * position=3 (the helmet slot in EquipmentSlot's own order).
 */
inline constexpr std::uint32_t kHunterHelmetHash = 4070132608U;

/**
 * The default Warlock's own equipped helmet, read the same way: definition_hash 3926141285 at
 * location=0, position=3, on this account's Warlock character. Confirmed a different item than
 * Eye of Another World itself, so this is a genuine legendary-armor transplant target.
 */
inline constexpr std::uint32_t kWarlockHelmetHash = 3926141285U;

/**
 * Seventh Seraph Boots, a Warlock legendary leg piece (definition_hash 1829417670), is the
 * legendary target for the Transversive Steps intrinsic so the exotic leg slot stays free.
 */
inline constexpr std::uint32_t kWarlockLegsHash = 1829417670U;

/** Ego Talon IV pieces the player equips as the legendary base set. */
inline constexpr std::uint32_t kEgoTalonHelmetHash = 0x70FB88E4U;
inline constexpr std::uint32_t kEgoTalonChestHash = 0x33C8B7D5U;
inline constexpr std::uint32_t kEgoTalonLegsHash = 0x5B509AEDU;
inline constexpr std::uint32_t kEgoTalonBondHash = 0x653C0DBAU;

/** Installed intrinsic perk hashes, read from the exotics' own socket data. */
inline constexpr std::uint32_t kEyeOfAnotherWorldPerkHash = 3927963100U;   // Cerebral Uplink
inline constexpr std::uint32_t kTransversiveStepsPerkHash = 0xC78E19B1U;   // Strange Protractor
inline constexpr std::uint32_t kVeritysBrowPerkHash = 1971489086U;         // The Fourth Magic
inline constexpr std::uint32_t kClawsOfAhamkaraPerkHash = 2637025676U;      // The Whispers
inline constexpr std::uint32_t kSanguineAlchemyPerkHash = 1420473289U;      // Blood Magic

/**
 * One transplanted exotic intrinsic and the fixed armor piece and socket it targets.
 * Year-3 armor carries an intrinsic socket at lane 7. The year-1 Ego Talon chest, legs and bond
 * have no intrinsic socket, so they use their empty armor-mod socket instead; the plug still
 * carries the exotic's sandbox perk.
 */
struct Grant {
    std::uint32_t armorHash;
    std::uint32_t perkHash;
    std::uint8_t lane;
};

inline constexpr std::array<Grant, 7> kGrants{{
    {kHunterHelmetHash, kEyeOfAnotherWorldPerkHash, 7},  // Eye of Another World
    {kWarlockHelmetHash, kEyeOfAnotherWorldPerkHash, 7}, // Eye of Another World
    {kWarlockLegsHash, kTransversiveStepsPerkHash, 7},   // Transversive Steps
    {kEgoTalonHelmetHash, kEyeOfAnotherWorldPerkHash, 7},
    {kEgoTalonChestHash, kVeritysBrowPerkHash, 2},
    {kEgoTalonLegsHash, kClawsOfAhamkaraPerkHash, 2},
    {kEgoTalonBondHash, kSanguineAlchemyPerkHash, 3},
}};

} // namespace dawn::client::content::items::packages::armor_solstice
