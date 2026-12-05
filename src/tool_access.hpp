// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "catalog.hpp"
#include <cymcp/resources.hpp>

namespace hub {
struct ToolAccess {
    std::shared_ptr<const cymcp::Registry> tools;
    std::shared_ptr<cymcp::ResourceRegistry> resources;
};
// Every transport keeps this pair together; retained results belong to its CallContext.
ToolAccess make_tool_access(std::shared_ptr<const cymcp::Registry>, const Options&);
} // namespace hub
