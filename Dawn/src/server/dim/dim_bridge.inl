#pragma once

// Local DIM bridge. The DIM frontend writes one command per line under
// <game>/Dawn/diml/commands.txt and reads <game>/Dawn/diml/results.txt. Commands
// are applied on the server service thread through the same prepared/committed
// state transitions the game's own equipment UI uses, then the external account
// mutation is published so the running client refreshes without a restart.

#include <Windows.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include "../../core/logging/log.h"
#include "../../state/build_data/items/item_catalog.h"
#include "../../state/runtime/runtime.h"
#include "../bap/runtime.h"

namespace dawn::server::dim {
namespace {

constexpr std::uint64_t kPollIntervalMs = 250;

std::filesystem::path directory() noexcept {
    std::array<wchar_t, 32768> path{};
    const DWORD size = GetModuleFileNameW(nullptr, path.data(),
                                          static_cast<DWORD>(path.size()));
    if (size == 0 || size >= path.size()) {
        return {};
    }
    std::error_code error;
    auto root = std::filesystem::path(path.data()).parent_path() / L"Dawn" / L"diml";
    std::filesystem::create_directories(root, error);
    return root;
}

[[nodiscard]] std::string field(std::string_view line, std::string_view key) noexcept {
    std::string needle{key};
    needle += '=';
    const std::size_t start = line.find(needle);
    if (start == std::string_view::npos) {
        return {};
    }
    const std::size_t first = start + needle.size();
    const std::size_t end = line.find(' ', first);
    return std::string{line.substr(first, end == std::string_view::npos ? end : end - first)};
}

[[nodiscard]] std::uint64_t number(const std::string& text) noexcept {
    return text.empty() ? 0 : std::strtoull(text.c_str(), nullptr, 0);
}

void append_result(const std::filesystem::path& root, std::string_view id, bool ok,
                   std::string_view message) noexcept {
    std::ofstream out{root / "results.txt", std::ios::app};
    if (!out) {
        return;
    }
    out << "id=" << id << " ok=" << (ok ? 1 : 0) << " message=" << message << '\n';
    out.flush();
}

bool apply_command(std::string_view line, std::string& message) noexcept {
    const std::string op = field(line, "op");
    const std::uint64_t instance = number(field(line, "instance"));
    const std::uint64_t character = number(field(line, "character"));
    const std::uint64_t plugHash = number(field(line, "plug"));
    const std::uint64_t lane = number(field(line, "lane"));
    bool changed = false;
    if (op == "equip") {
        state::PendingEquipmentSwap mutation{};
        if (!state::prepare_equipment_swap(instance, mutation)
            || !state::commit_equipment_swap(mutation)) {
            message = "equip rejected";
            return false;
        }
    } else if (op == "unequip") {
        state::PendingEquipmentSwap mutation{};
        if (!state::prepare_equipment_unequip(instance, mutation)
            || !state::commit_equipment_swap(mutation)) {
            message = "unequip rejected";
            return false;
        }
    } else if (op == "select") {
        if (!state::set_selected_character(character, changed)) {
            message = "select rejected";
            return false;
        }
    } else if (op == "socket") {
        state::build_data::items::Definition plug{};
        if (!state::build_data::items::find_hash(static_cast<std::uint32_t>(plugHash), plug)) {
            message = "plug not installed";
            return false;
        }
        state::PendingSocketPlug mutation{};
        if (!state::prepare_socket_plug(instance, static_cast<std::uint8_t>(lane),
                                        plug.definitionIndex, mutation)
            || !state::commit_socket_plug(mutation)) {
            message = "socket rejected";
            return false;
        }
    } else {
        message = "unknown op";
        return false;
    }
    const std::size_t published = bap::publish_external_account_mutation();
    message = published != 0 ? "applied live" : "applied; client refresh pending";
    return true;
}

} // namespace

/** Polls the DIM command file once. Called from the server service slice. */
void service(std::uint64_t now) noexcept {
    static std::uint64_t next{};
    if (now < next) {
        return;
    }
    next = now + kPollIntervalMs;
    const auto root = directory();
    if (root.empty()) {
        return;
    }
    const auto commands = root / "commands.txt";
    std::ifstream in{commands};
    if (!in) {
        return;
    }
    std::string line;
    bool any{};
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        any = true;
        const std::string id = field(line, "id");
        std::string message;
        const bool ok = apply_command(line, message);
        append_result(root, id, ok, message);
        std::array<char, 320> log{};
        std::snprintf(log.data(), log.size(), "ev=diml id=%.*s op=%.*s ok=%u message=%.*s",
                      static_cast<int>(id.size()), id.data(),
                      static_cast<int>(field(line, "op").size()), field(line, "op").data(),
                      ok ? 1U : 0U, static_cast<int>(message.size()), message.data());
        core::log::write(core::log::Channel::server, core::log::Level::info, log.data());
    }
    in.close();
    if (any) {
        std::ofstream clear{commands, std::ios::trunc};
    }
}

} // namespace dawn::server::dim
