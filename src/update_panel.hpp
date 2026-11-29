// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include "cyinstaller.hpp"
#include <future>

namespace hub {
class UpdatePanel {
public:
    explicit UpdatePanel(std::string updated_from);
    ~UpdatePanel();
    bool tick(bool initialized, const Options& options);
    void draw(bool& open, const Options& options, bool can_exit);
    bool available() const { return !latest_.empty(); }

private:
    enum class Request { startup, confirm, automatic, manual, download };
    void start(Request request, std::vector<std::string> arguments);
    void complete(const InstallerResult& result, const Options& options);

    CyInstaller engine_;
    cymcp::Cancellation cancellation_;
    std::future<InstallerResult> pending_;
    Request request_ = Request::startup;
    cymcp::Clock::time_point next_auto_ = cymcp::Clock::time_point::max();
    std::string updated_from_, latest_, status_, error_;
    bool confirm_pending_ = false, ready_ = false, exit_ = false;
};

void register_update_translations();
} // namespace hub
