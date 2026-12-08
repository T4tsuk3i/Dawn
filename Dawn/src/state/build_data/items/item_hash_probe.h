#pragma once

namespace dawn::state::build_data::items {

/**
 * Diagnostic: when `core::settings::get().client.probeItemHash` is nonzero and the item catalog
 * is ready, resolves that hash once and logs its tier/bucket and every socket lane's real plug
 * members (`ev=item_probe`) to the log. Runs at most once per process; safe to call every frame.
 */
void ensure_item_probe() noexcept;

} // namespace dawn::state::build_data::items
