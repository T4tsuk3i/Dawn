#pragma once

#include <cstdint>

#include "../account/inventory/inventory_state.h"
#include "../build_data/items/details/definition.h"
#include "../build_data/items/item_catalog.h"

namespace dawn::state::runtime::detail {

/**
 * Authors one eligible weapon or armour instance's random bytes, rolled ordinary-socket plugs,
 * masterwork, and owned-row offer masks from the installed build-data catalogs.
 *
 * Every item-level refusal happens before the item is touched, so a refused item keeps the curated
 * native defaults whole. Cosmetics, ghosts, vehicles, ships, subclasses, exotics, and definitions
 * without a usable ordinary socket block are refused. Individual malformed or unrepresentable
 * lanes safely retain their authored plug while other valid lanes may still roll.
 *
 * Armour rolls the stat-allocation columns, which is what gives a reacquired piece a concrete
 * stat spread; a weapon rolls its perk columns.
 *
 * @param item Authored item instance updated in place.
 * @param itemDefinition Base item definition, used to gate on bucket and tier.
 * @param itemDetail Base item detail, socket, and stat data used to author the roll.
 * @param seed 64-bit entropy seed, mixed before the instance is folded in.
 * @return True when the item passed the item-level gates and received random-roll state.
 */
[[nodiscard]] bool roll_random_bytes(account::inventory::Item& item,
                                     const build_data::items::Definition& itemDefinition,
                                     const build_data::items::details::Definition& itemDetail,
                                     std::uint64_t seed) noexcept;

/**
 * Authors the same socket state without folding the instance into the seed.
 *
 * Collections reacquisition uses this so one definition always returns the same perks and, for
 * armour, the same stat spread. The pull is still a fresh instance; only the socket choices are
 * deterministic.
 *
 * @param item Authored item instance updated in place.
 * @param itemDefinition Base item definition, used to gate on bucket and tier.
 * @param itemDetail Base item detail, socket, and stat data used to author the roll.
 * @param seed Stable definition/collectible seed, never mixed with the new instance id.
 * @return True when the item passed the item-level gates and received static socket state.
 */
[[nodiscard]] bool roll_static_bytes(account::inventory::Item& item,
                                     const build_data::items::Definition& itemDefinition,
                                     const build_data::items::details::Definition& itemDetail,
                                     std::uint64_t seed) noexcept;

} // namespace dawn::state::runtime::detail
