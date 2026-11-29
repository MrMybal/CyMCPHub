// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "catalog.hpp"
#include "journal.hpp"

namespace hub {
inline constexpr char controlled_mcp_principal[] = "cymcphub:controlled-mcp";

Json inventory_metadata(const Snapshot& snapshot, bool scan_ports);
std::shared_ptr<cymcp::Registry> make_hub_registry(Options options, std::shared_ptr<Journal> journal,
                                                  bool control_mcp_operations = false);
} // namespace hub
