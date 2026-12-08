#include <algorithm>
#include <array>
#include <cstring>
#include <iterator>
#include <optional>

#include "../../../../core/logging/log.h"
#include "../../../../state/account/account_state.h"
#include "../../../../state/build_data/items/item_catalog.h"
#include "../../../../state/runtime/runtime.h"
#include "armor_solstice.h"
#include "internal.h"
#include "wildfire.h"

namespace dawn::client::content::items::packages {
namespace {

namespace domain = state::build_data::items::details;

/** @param bucketId Inventory bucket. @return Its equipment slot, or none when not equippable. */
[[nodiscard]] std::optional<std::int8_t> equipment_slot(std::uint8_t bucketId) noexcept {
    state::build_data::inventory::buckets::Descriptor descriptor{};
    if (state::build_data::find_inventory_bucket_descriptor(bucketId, descriptor)
        && descriptor.equipmentSlot
               != state::build_data::inventory::buckets::kUnavailableEquipmentSlot) {
        return descriptor.equipmentSlot;
    }
    return std::nullopt;
}

/** @param row Package row. @return Its cached detail form. */
[[nodiscard]] domain::Definition to_detail(const tables::items::Row& row) noexcept {
    domain::Definition detail{};
    detail.definitionIndex = row.definitionIndex;
    detail.definitionHash = row.definitionHash;
    detail.bucketId = row.bucketId;
    detail.maxStackSize = row.maxStackSize;
    detail.instancedDefinitionState = row.instanced ? domain::InstancedDefinitionState::instanced
                                                    : domain::InstancedDefinitionState::stackable;
    detail.equipmentSlot =
        row.equipmentSlot.has_value() ? row.equipmentSlot : equipment_slot(row.bucketId);
    detail.ordinarySocketState =
        row.hasSockets ? domain::OrdinarySocketState::present : domain::OrdinarySocketState::absent;
    detail.ordinarySocketCount = row.socketCount;
    for (std::size_t lane = 0; lane < detail.initialPlugIndices.size(); ++lane) {
        detail.initialPlugIndices[lane] = row.initialPlugs[lane];
        detail.socketTypes[lane] = row.socketTypes[lane];
    }
    detail.socketEntryListIndex = row.socketEntryListIndex;
    // Every field below comes from the package blob only; the loaded definition is never read.
    const std::size_t stats =
        row.statCount < detail.stats.size() ? row.statCount : detail.stats.size();
    for (std::size_t entry = 0; entry < stats; ++entry) {
        detail.stats[entry] = {row.statRows[entry], row.statValues[entry]};
    }
    detail.statCount = static_cast<std::uint8_t>(stats);
    detail.gearArtIndex = row.gearArtIndex;
    for (std::size_t index = 0; index < detail.artArrangementIndices.size(); ++index) {
        detail.artArrangementIndices[index] = row.artArrangementIndices[index];
    }
    const std::size_t perks = row.sandboxPerkCount < detail.sandboxPerks.size()
                                  ? row.sandboxPerkCount
                                  : detail.sandboxPerks.size();
    for (std::size_t entry = 0; entry < perks; ++entry) {
        detail.sandboxPerks[entry] = row.sandboxPerks[entry];
    }
    detail.sandboxPerkCount = static_cast<std::uint8_t>(perks);
    const std::size_t overrides = row.renderOverrideCount < detail.renderOverrides.size()
                                      ? row.renderOverrideCount
                                      : detail.renderOverrides.size();
    for (std::size_t entry = 0; entry < overrides; ++entry) {
        detail.renderOverrides[entry] = {row.renderOverrides[entry].stage,
                                         row.renderOverrides[entry].key,
                                         row.renderOverrides[entry].value};
    }
    detail.renderOverrideCount = static_cast<std::uint8_t>(overrides);
    return detail;
}

/** The constants blob's own 8-byte prefix comes before every offset the client quotes. */
constexpr std::size_t kConstantsPrefix = 8;
/** Client offset of the stat row the banner's power number is searched by. */
constexpr std::size_t kLightStatRowOffset = 592;
/** Build-86657 sub_140553ED0 reads the weapon Power stat row at this client offset. */
constexpr std::size_t kWeaponPowerStatRowOffset = 606;
/**
 * Client offsets of the 6 character stat rows, in the two runs the blob stores them in.
 * The client reads these as 6 separate scalars, not as one array, so each is named here.
 */
constexpr std::size_t kCharacterStatRowOffsets[]{593, 594, 595, 622, 623, 624};

} // namespace

/** Collects the authored equipment and plug hashes every configured character names. */
bool collect_authored_hashes(AuthoredHashes& output) noexcept {
    output = {};
    const state::AccountState account = state::account_snapshot();
    if (!state::account::valid(account)) {
        return false;
    }
    const auto append = [&output](const state::account::inventory::Item& item) noexcept {
        if (output.count >= output.values.size()) {
            return false;
        }
        output.values[output.count++] = item.definitionHash;
        for (std::size_t lane = 0; lane < item.sockets.plugCount; ++lane) {
            if (!item.sockets.plugs[lane].has_value()) {
                continue;
            }
            if (output.count >= output.values.size()) {
                return false;
            }
            output.values[output.count++] = *item.sockets.plugs[lane];
        }
        return true;
    };
    for (std::size_t character = 0; character < account.characterCount; ++character) {
        for (const auto& item : account.characters[character].equipment.slots) {
            if (!item.has_value()) {
                continue;
            }
            if (!append(*item)) {
                return false;
            }
        }
        const state::account::inventory::CharacterItems& inventory =
            account.characters[character].inventory;
        for (std::size_t item = 0; item < inventory.count; ++item) {
            if (!append(inventory.values[item])) {
                return false;
            }
        }
    }
    const auto end = output.values.begin() + static_cast<std::ptrdiff_t>(output.count);
    std::sort(output.values.begin(), end);
    output.count =
        static_cast<std::size_t>(std::unique(output.values.begin(), end) - output.values.begin());
    return output.count != 0;
}

/** @param hashes Sorted authored hashes. @param hash Row hash. @return True when authored. */
bool authored(const AuthoredHashes& hashes, std::uint32_t hash) noexcept {
    const auto begin = hashes.values.begin();
    const auto end = begin + static_cast<std::ptrdiff_t>(hashes.count);
    return std::binary_search(begin, end, hash);
}

/** @return True when the row's bucket maps to a supported equipment slot. */
bool equippable(const tables::items::Row& row) noexcept {
    return row.equipmentSlot.has_value() || equipment_slot(row.bucketId).has_value();
}

/** Applies the bucket-definition equipment mapping and publishes the complete bucket table. */
bool publish_buckets(Storage& storage) noexcept {
    namespace buckets = state::build_data::inventory::buckets;
    if (state::build_data::inventory_bucket_descriptors_ready()) {
        return true;
    }
    if (storage.bucketCount == 0 || storage.bucketCount > storage.bucketRows.size()) {
        return false;
    }
    bool hasEquipmentSlot = false;
    for (std::size_t index = 0; index < storage.bucketCount; ++index) {
        buckets::Descriptor& descriptor = storage.bucketRows[index];
        descriptor.equipmentSlot = storage.equipmentSlotByBucket[descriptor.bucketId];
        hasEquipmentSlot =
            hasEquipmentSlot || descriptor.equipmentSlot != buckets::kUnavailableEquipmentSlot;
    }
    return hasEquipmentSlot
           && state::build_data::publish_inventory_bucket_descriptors(
               std::span(storage.bucketRows).first(storage.bucketCount));
}

/** Adds one definition index to the deduplicated requested set. */
void request(std::uint16_t definitionIndex, DetailRequests& requested) noexcept {
    if (static_cast<std::size_t>(definitionIndex) < requested.size()) {
        requested.set(definitionIndex);
    }
}

/** Adds every socket lane's initial plug to the requested set. */
void append_initial_plugs(const tables::items::Row& row,
                          std::uint64_t itemDefinitionCount,
                          DetailRequests& requested) noexcept {
    for (std::size_t lane = 0; lane < row.socketCount; ++lane) {
        if (row.initialPlugs[lane] == tables::items::kUnavailablePlug
            || row.initialPlugs[lane] >= itemDefinitionCount) {
            continue;
        }
        request(row.initialPlugs[lane], requested);
    }
}

/** Materializes requested native indices in ascending order. */
bool materialize_requests(const DetailRequests& requested,
                          std::span<std::uint16_t> output,
                          std::size_t& count) noexcept {
    count = 0;
    for (std::size_t index = 0; index < requested.size(); ++index) {
        if (!requested.test(index)) {
            continue;
        }
        if (count >= output.size()) {
            count = 0;
            return false;
        }
        output[count++] = static_cast<std::uint16_t>(index);
    }
    return true;
}

/**
 * Rewrites the initial socket plug of one fixed armor piece with its transplanted exotic
 * intrinsic, so it spawns carrying that perk in mod slot 2. Every other item is untouched.
 */
void apply_armor_solstice_initial_plug(tables::items::Row& item) noexcept {
    const armor_solstice::Grant* grant = nullptr;
    for (const armor_solstice::Grant& candidate : armor_solstice::kGrants) {
        if (item.definitionHash == candidate.armorHash) {
            grant = &candidate;
            break;
        }
    }
    if (grant == nullptr || grant->lane >= item.socketCount) {
        return;
    }
    state::build_data::items::Definition plugDefinition{};
    if (!state::build_data::items::find_hash(grant->perkHash, plugDefinition)) {
        core::log::writef(core::log::Channel::client,
                          core::log::Level::error,
                          "ev=armor_solstice stage=initial_plug hash=%u result=unresolved",
                          grant->perkHash);
        return;
    }
    item.initialPlugs[grant->lane] = plugDefinition.definitionIndex;
    core::log::writef(core::log::Channel::client,
                      core::log::Level::info,
                      "ev=armor_solstice stage=initial_plug item=%u lane=%u hash=%u index=%u result=ok",
                      item.definitionHash,
                      static_cast<unsigned>(grant->lane),
                      grant->perkHash,
                      static_cast<unsigned>(plugDefinition.definitionIndex));
}

/**
 * Rewrites Wildfire's initial socket plugs with its transplanted donors, so it spawns carrying
 * them instead of its native intrinsic and trait picks. Every other item is untouched.
 */
void apply_wildfire_initial_plugs(tables::items::Row& item) noexcept {
    if (item.definitionHash != wildfire::kBaseItemHash) {
        return;
    }
    for (const wildfire::Donor& donor : wildfire::kDonors) {
        if (donor.lane >= item.socketCount) {
            continue;
        }
        state::build_data::items::Definition plugDefinition{};
        if (!state::build_data::items::find_hash(donor.plugHash, plugDefinition)) {
            core::log::writef(core::log::Channel::client,
                              core::log::Level::error,
                              "ev=wildfire stage=initial_plug lane=%u hash=%u result=unresolved",
                              static_cast<unsigned>(donor.lane),
                              donor.plugHash);
            continue;
        }
        item.initialPlugs[donor.lane] = plugDefinition.definitionIndex;
        core::log::writef(core::log::Channel::client,
                          core::log::Level::info,
                          "ev=wildfire stage=initial_plug lane=%u hash=%u index=%u result=ok",
                          static_cast<unsigned>(donor.lane),
                          donor.plugHash,
                          static_cast<unsigned>(plugDefinition.definitionIndex));
    }
}

/**
 * Every weapon gains Full Auto Trigger System, so holding the fire button fires it automatically
 * without spending a trait column. Weapons carry several different weapon-mod socket types in this
 * build (damage mods and empty mod sockets), so the lane is found by socket type instead of the
 * one type-695 lane Thin Line happens to use. Exotics with no mod socket fall back to an unused
 * lane when the definition has one.
 */
void apply_full_auto_mod(tables::items::Row& item) noexcept {
    constexpr std::uint8_t kWeaponBuckets[] = {0, 1, 2};
    constexpr std::uint32_t kFullAutoHash = 4'267'945'040U;
    constexpr std::uint16_t kNoSocketType = 0xFFFF;
    /** Empty weapon-mod plug bucket; preferring it leaves an equipped damage mod alone. */
    constexpr std::uint8_t kEmptyModBucket = 37;
    constexpr auto weapon_mod_type = [](std::uint16_t type) noexcept {
        return type == 68 || type == 69 || type == 70 || type == 484
               || (type >= 687 && type <= 703);
    };
    if (std::find(std::begin(kWeaponBuckets), std::end(kWeaponBuckets), item.bucketId)
        == std::end(kWeaponBuckets)) {
        return;
    }
    state::build_data::items::Definition plugDefinition{};
    if (!state::build_data::items::find_hash(kFullAutoHash, plugDefinition)) {
        core::log::write(core::log::Channel::client,
                         core::log::Level::error,
                         "ev=full_auto stage=mod_plug result=unresolved");
        return;
    }
    std::int32_t emptyModLane = -1;
    std::int32_t modLane = -1;
    std::int32_t unusedLane = -1;
    for (std::size_t index = 0; index < item.socketCount && index < 12; ++index) {
        const std::uint16_t type = item.socketTypes[index];
        if (type == kNoSocketType) {
            if (unusedLane < 0) {
                unusedLane = static_cast<std::int32_t>(index);
            }
            continue;
        }
        if (!weapon_mod_type(type)) {
            continue;
        }
        if (modLane < 0) {
            modLane = static_cast<std::int32_t>(index);
        }
        state::build_data::items::Definition current{};
        if (state::build_data::items::find_index(item.initialPlugs[index], current)
            && current.bucketId == kEmptyModBucket) {
            emptyModLane = static_cast<std::int32_t>(index);
            break;
        }
    }
    const std::int32_t lane = emptyModLane >= 0 ? emptyModLane
                              : modLane >= 0    ? modLane
                              : unusedLane;
    if (lane < 0) {
        return;
    }
    item.initialPlugs[static_cast<std::size_t>(lane)] = plugDefinition.definitionIndex;
    core::log::writef(core::log::Channel::client,
                      core::log::Level::info,
                      "ev=full_auto stage=mod_plug item=%u lane=%u type=%u hash=%u result=ok",
                      item.definitionHash,
                      static_cast<unsigned>(lane),
                      static_cast<unsigned>(item.socketTypes[static_cast<std::size_t>(lane)]),
                      kFullAutoHash);
}

/** Reads one requested definition and turns it into its cached detail form. */
bool build_detail(const DetailSource& source,
                  std::uint16_t definitionIndex,
                  domain::Definition& detail,
                  tables::items::Row& item) noexcept {
    tables::IndexRow indexRow{};
    item = {};
    item.definitionIndex = definitionIndex;
    if (!tables::index_row(source.table, source.array, definitionIndex, indexRow)
        || !reader::read_tag(
            *source.source, *source.scratch, indexRow.targetTag, *source.definition)
        || !tables::items::read_definition(std::span<const std::byte>{*source.definition}, item)) {
        return false;
    }
    item.definitionHash = indexRow.definitionHash;
    apply_armor_solstice_initial_plug(item);
    apply_wildfire_initial_plugs(item);
    apply_full_auto_mod(item);
    detail = to_detail(item);
    return true;
}

/** Reads the stat rows the installed investment constants blob names. */
bool read_investment_constants(const reader::Source& source,
                               reader::Scratch& scratch,
                               std::span<const std::byte> root,
                               std::vector<std::byte>& blob,
                               state::build_data::constants::InvestmentConstants& output) noexcept {
    output = {};
    std::uint32_t tag = 0;
    if (!tables::slot_tag(root, tables::kInvestmentConstantsSlot, tag) || tag == 0
        || !reader::read_tag(source, scratch, tag, blob)) {
        return false;
    }
    const std::size_t last =
        kConstantsPrefix + kCharacterStatRowOffsets[std::size(kCharacterStatRowOffsets) - 1];
    if (blob.size() <= last) {
        return false;
    }
    output.lightStatRow =
        std::to_integer<std::uint8_t>(blob[kConstantsPrefix + kLightStatRowOffset]);
    output.weaponPowerStatRow =
        std::to_integer<std::uint8_t>(blob[kConstantsPrefix + kWeaponPowerStatRowOffset]);
    for (std::size_t row = 0; row < std::size(kCharacterStatRowOffsets); ++row) {
        output.characterStatRows[row] =
            std::to_integer<std::uint8_t>(blob[kConstantsPrefix + kCharacterStatRowOffsets[row]]);
    }
    output.extracted = output.weaponPowerStatRow < state::build_data::constants::kStatRowCount;
    return output.extracted;
}

} // namespace dawn::client::content::items::packages
