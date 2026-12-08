#include "item_hash_probe.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>

#include "../../../core/logging/log.h"
#include "../../../core/settings/settings.h"
#include "../runtime.h"
#include "item_catalog.h"
#include "socket_plugs/definition.h"

namespace dawn::state::build_data::items {
namespace {

std::atomic_bool g_probed{false};

/** One lane's members accumulate into this scratch line before it is logged whole. */
struct LaneScratch {
    std::array<char, 384> buf{};
    std::size_t pos{};
};

[[nodiscard]] bool visit_member(void* context, socket_plugs::Member member) noexcept {
    auto& scratch = *static_cast<LaneScratch*>(context);
    Definition plugDefinition{};
    const bool found = find_index(member, plugDefinition);
    std::array<char, 48> piece{};
    const int written = std::snprintf(piece.data(),
                                      piece.size(),
                                      " %u:0x%X",
                                      static_cast<unsigned>(member),
                                      found ? plugDefinition.definitionHash : 0U);
    if (written > 0 && scratch.pos + static_cast<std::size_t>(written) < scratch.buf.size()) {
        std::memcpy(scratch.buf.data() + scratch.pos, piece.data(), static_cast<std::size_t>(written));
        scratch.pos += static_cast<std::size_t>(written);
    }
    return true;
}

} // namespace

void ensure_item_probe() noexcept {
    if (g_probed.load(std::memory_order_acquire)) {
        return;
    }
    const std::uint32_t hash = core::settings::get().client.probeItemHash;
    if (hash == 0 || !item_definitions_ready()) {
        return;
    }
    g_probed.store(true, std::memory_order_release);
    Definition item{};
    const bool found = find_hash(hash, item);
    core::log::writef(core::log::Channel::client,
                      core::log::Level::error,
                      "ev=item_probe hash=%u found=%d index=%u bucket=%u tier=%u",
                      hash,
                      static_cast<int>(found),
                      found ? static_cast<unsigned>(item.definitionIndex) : 0U,
                      found ? static_cast<unsigned>(item.bucketId) : 0U,
                      found ? static_cast<unsigned>(item.tier) : 0U);
    if (!found) {
        return;
    }
    for (std::uint8_t lane = 0; lane < socket_plugs::kLaneCapacity; ++lane) {
        LaneScratch scratch{};
        const int header = std::snprintf(scratch.buf.data(),
                                         scratch.buf.size(),
                                         "ev=item_probe hash=%u lane=%u members:",
                                         hash,
                                         static_cast<unsigned>(lane));
        scratch.pos = header > 0 ? static_cast<std::size_t>(header) : 0;
        if (!visit_socket_plug_pool(item.definitionIndex, lane, &visit_member, &scratch)) {
            continue;
        }
        core::log::write(core::log::Channel::client,
                         core::log::Level::error,
                         {scratch.buf.data(), scratch.pos});
    }
}

} // namespace dawn::state::build_data::items
