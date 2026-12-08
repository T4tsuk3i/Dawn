#include "../../../../state/build_data/runtime.h"
#include "../../../../core/logging/log.h"
#include <atomic>
#include <cstdio>
#include "internal.h"

namespace dawn::middleware::datagen::character_record::appearance {
namespace {

namespace buckets = state::build_data::abilities;

/**
 * Reports the selected character's 12 ability buckets once per run. The client's
 * cooldown path resolves these hashes to ability definitions, so this is the exact
 * set a cooldown investigation has to follow.
 */
void report_ability_buckets(const state::CharacterState& character,
                            std::uint16_t entryList,
                            const buckets::Definition& published) noexcept {
    static std::atomic<bool> reported{};
    if (!character.selected || reported.exchange(true, std::memory_order_relaxed)) {
        return;
    }
    std::array<char, 256> line{};
    const int header = std::snprintf(line.data(), line.size(),
        "ev=ability stage=probe list=%u sel=%u/%u/%u/%u/%u overflow=%u",
        static_cast<unsigned>(entryList),
        static_cast<unsigned>(character.movementAbilityEntry),
        static_cast<unsigned>(character.grenadeAbilityEntry),
        static_cast<unsigned>(character.superAbilityEntry),
        static_cast<unsigned>(character.meleeAbilityEntry),
        static_cast<unsigned>(character.classAbilityEntry),
        static_cast<unsigned>(published.overflowCount));
    if (header > 0) {
        core::log::write(core::log::Channel::middleware, core::log::Level::info,
            {line.data(), static_cast<std::size_t>(header)});
    }
    for (std::size_t bucket = 0; bucket < published.buckets.size(); ++bucket) {
        const buckets::Bucket& value = published.buckets[bucket];
        if (value.hashCount == 0) { continue; }
        const int size = std::snprintf(line.data(), line.size(),
            "ev=ability stage=bucket b=%zu kind=%u count=%u h=%08X,%08X,%08X,%08X",
            bucket, static_cast<unsigned>(value.kind),
            static_cast<unsigned>(value.hashCount),
            value.hashes[0], value.hashes[1], value.hashes[2], value.hashes[3]);
        if (size > 0 && static_cast<std::size_t>(size) < line.size()) {
            core::log::write(core::log::Channel::middleware, core::log::Level::info,
                {line.data(), static_cast<std::size_t>(size)});
        }
    }
}

/** @param character Authored character. @return Its 5 selected socket entries. */
[[nodiscard]] buckets::Selection selection_of(const state::CharacterState& character) noexcept {
    return {character.movementAbilityEntry,
            character.grenadeAbilityEntry,
            character.superAbilityEntry,
            character.meleeAbilityEntry,
            character.classAbilityEntry};
}

} // namespace

/** Fills the 12 ability buckets from the character's subclass and ability picks. */
bool apply_ability_buckets(const state::CharacterState& character,
                           const family4::loadout::ResolvedInstances& instances,
                           layout::Appearance& appearance) noexcept {
    for (std::size_t index = 0; index < instances.itemCount; ++index) {
        if (instances.items[index].equipmentSlot != kSubclassEquipmentSlot) {
            continue;
        }
        details::Definition detail{};
        buckets::Definition published{};
        if (!state::build_data::find_configured_item_detail(
                instances.items[index].instance.baseDefinitionIndex, detail)
            || !state::build_data::find_ability_buckets(
                detail.socketEntryListIndex, selection_of(character), published)) {
            return false;
        }
        report_ability_buckets(character, detail.socketEntryListIndex, published);
        for (std::size_t bucket = 0; bucket < appearance.abilityBuckets.size(); ++bucket) {
            layout::AbilityBucket& target = appearance.abilityBuckets[bucket];
            target.kind = static_cast<std::int8_t>(published.buckets[bucket].kind);
            for (std::size_t entry = 0; entry < published.buckets[bucket].hashCount; ++entry) {
                target.hashes[entry] = published.buckets[bucket].hashes[entry];
            }
        }
        // The overflow bank takes the subclass hashes no bucket category claims. Whatever it does
        // not fill stays at the no-hash sentinel for the equipped plug hashes to take.
        for (std::size_t entry = 0; entry < published.overflowCount; ++entry) {
            appearance.overflowHashes[entry] = published.overflow[entry];
        }
        return true;
    }
    // A character with no subclass equipped publishes empty buckets, which is what the client
    // computes for it as well.
    return true;
}

} // namespace dawn::middleware::datagen::character_record::appearance
