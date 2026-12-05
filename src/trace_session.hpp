// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cymcp/insight.hpp>
#include "platform.hpp"
#include <iostream>
#if CYMCP_INSIGHT_ENABLED
#include <CyInsightLib/CyInsight.hpp>
#endif

namespace hub {
// Created by the entry point, before all producers; stopped after their workers join.
class TraceSession {
#if CYMCP_INSIGHT_ENABLED
    cyi::Session session_;
#endif
public:
    TraceSession() {
#if CYMCP_INSIGHT_ENABLED
        const auto path = environment_path("CYMCP_HUB_TRACE_FILE");
        if (!path.empty()) {
            cyi::Config config;
            config.file = cymcp::path_utf8(path);
            std::string error;
            if (!session_.Start(config, error)) std::cerr << "Cannot start Hub trace capture\n";
        }
#endif
        CYMCP_INSIGHT_THREAD_NAME("Hub/Main");
    }
    ~TraceSession() {
#if CYMCP_INSIGHT_ENABLED
        session_.Stop();
#endif
    }
};
} // namespace hub
