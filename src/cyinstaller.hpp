// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "catalog.hpp"

namespace hub {
struct InstallerResult {
    int code;
    Json event;
};

class CyInstaller {
public:
    explicit CyInstaller(fs::path root);
    bool managed() const;
    InstallerResult run(const std::vector<std::string>& arguments, const cymcp::Cancellation& cancellation) const;
    void apply(std::string_view version, const Options& options) const;
    void show_rollback(const Options& options) const;

private:
    fs::path directory_, cli_, ui_;
};
} // namespace hub
