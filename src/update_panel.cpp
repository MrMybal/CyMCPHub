// SPDX-FileCopyrightText: 2026 Cyberalien
// SPDX-License-Identifier: GPL-3.0-only

#include "update_panel.hpp"
#include "platform.hpp"
#include "ui_kit.hpp"

#include <cyui/Core.h>

namespace hub {
using cyui::tr;

void register_update_translations() {
    cyui::registerTranslations("fr", {
        {"Check for updates", "Rechercher une mise à jour"},
        {"Download update", "Télécharger la mise à jour"},
        {"Quit and update", "Quitter et mettre à jour"},
        {"CyInstaller is working…", "CyInstaller est en cours…"},
        {"Installed version", "Version installée"}, {"Available version", "Version disponible"},
        {"CyMCPHub is up to date.", "CyMCPHub est à jour."},
        {"A verified update is ready to install.", "Une mise à jour vérifiée est prête à être installée."},
        {"Install or repair CyMCPHub with the CyInstaller setup to enable updates.",
         "Installez ou réparez CyMCPHub avec le setup CyInstaller pour activer les mises à jour."},
        {"CyInstaller updates are unavailable on macOS.", "Les mises à jour CyInstaller sont indisponibles sur macOS."},
        {"Updated from version", "Mise à jour depuis la version"},
        {"Save your edits and finish the current operation before installing.",
         "Enregistrez vos modifications et terminez l’opération en cours avant l’installation."},
        {"CyMCPHub will close and restart after CyInstaller applies the update.",
         "CyMCPHub se fermera puis redémarrera après l’installation par CyInstaller."},
        {"Cached update information (offline).", "Informations de mise à jour en cache (hors ligne)."},
    });
}

UpdatePanel::UpdatePanel(std::string updated_from) : engine_(executable_path().parent_path()),
    updated_from_(std::move(updated_from)) {
    if (engine_.managed()) start(Request::startup, {"startup"});
}

UpdatePanel::~UpdatePanel() { cancellation_.cancel(); }

void UpdatePanel::start(Request request, std::vector<std::string> arguments) {
    if (pending_.valid()) return;
    error_.clear();
    if (request == Request::manual || request == Request::automatic) {
        latest_.clear();
        status_.clear();
        ready_ = false;
    }
    request_ = request;
    if (request == Request::automatic) next_auto_ = cymcp::Clock::now() + std::chrono::hours(1);
    auto cancel = cancellation_.child();
    cancel.deadline = cymcp::Clock::now() + (request == Request::download ? std::chrono::minutes(15) : std::chrono::seconds(60));
    pending_ = std::async(std::launch::async, [engine = engine_, cancel, arguments = std::move(arguments)] {
        return engine.run(arguments, cancel);
    });
}

void UpdatePanel::complete(const InstallerResult& result, const Options& options) {
    switch (request_) {
    case Request::startup:
        if (result.code == 103) {
            engine_.show_rollback(options);
            exit_ = true;
            return;
        }
        if (result.code == 0) { confirm_pending_ = true; return; }
        break;
    case Request::confirm:
        if (result.code == 0) {
            next_auto_ = cymcp::Clock::now();
            return;
        }
        break;
    case Request::automatic:
    case Request::manual:
        if (result.code == 0 || result.code == 100 || result.code == 102) {
            latest_ = result.code == 0 ? std::string{} : result.event.value("latest_version", std::string{});
            ready_ = result.code == 102 && !latest_.empty();
            const auto state = result.event.value("status", std::string{});
            status_ = result.event.value("offline", false) ? tr("Cached update information (offline).") :
                state == "up_to_date" ? tr("CyMCPHub is up to date.") : std::string{};
            return;
        }
        break;
    case Request::download:
        if (result.code == 102 && result.event.value("version", std::string{}) == latest_) {
            ready_ = true;
            return;
        }
        break;
    }
    error_ = cymcp::redact_error_message(result.event.value("message", "CyInstaller error " + std::to_string(result.code)));
}

bool UpdatePanel::tick(bool initialized, const Options& options) {
    using namespace std::chrono_literals;
    if (pending_.valid() && pending_.wait_for(0s) == std::future_status::ready) {
        try { complete(pending_.get(), options); }
        catch (const std::exception& error) { error_ = cymcp::redact_error_message(error.what()); }
    }
    if (confirm_pending_ && initialized) {
        confirm_pending_ = false;
        start(Request::confirm, {"confirm"});
    }
    if (!exit_ && !pending_.valid() && cymcp::Clock::now() >= next_auto_)
        start(Request::automatic, {"check", "--auto"});
    return !exit_;
}

void UpdatePanel::draw(bool& open, const Options& options, bool can_exit) {
    if (!open) return;
    const auto title = tr("Updates") + "###updates";
    if (!cyui::beginModal(title.c_str(), &open, 520)) return;

    cyui::textDim("%s %s", tr("Installed version").c_str(), CYMCP_HUB_VERSION);
    if (!updated_from_.empty()) cyui::textDim("%s %s", tr("Updated from version").c_str(), updated_from_.c_str());
    if (!latest_.empty()) ImGui::Text("%s %s", tr("Available version").c_str(), latest_.c_str());

    if (!engine_.managed()) {
#ifdef __APPLE__
        const auto guidance = tr("CyInstaller updates are unavailable on macOS.");
#else
        const auto guidance = tr("Install or repair CyMCPHub with the CyInstaller setup to enable updates.");
#endif
        cyui::callout(cyui::Tone::info, guidance.c_str());
    } else {
        if (!status_.empty()) cyui::callout(cyui::Tone::info, status_.c_str());
        if (!error_.empty()) cyui::callout(cyui::Tone::error, error_.c_str());
        if (pending_.valid()) {
            cyui::spinner("##update-busy", ImGui::GetFontSize() * 0.36f);
            ImGui::SameLine();
            cyui::textDim("%s", tr("CyInstaller is working…").c_str());
        }
        const cyui::ScopedDisabled disabled(pending_.valid() || confirm_pending_);
        if (cyui::button(tr("Check for updates").c_str())) start(Request::manual, {"check"});
        if (!latest_.empty() && !ready_) {
            ImGui::SameLine();
            if (cyui::primaryButton(tr("Download update").c_str()))
                start(Request::download, {"update", "--download-only", "--version", latest_});
        }
        if (ready_) {
            cyui::callout(cyui::Tone::success, tr("A verified update is ready to install.").c_str());
            kit::wrapped_dim(tr("CyMCPHub will close and restart after CyInstaller applies the update."));
            if (!can_exit) kit::wrapped_dim(tr("Save your edits and finish the current operation before installing."));
            const cyui::ScopedDisabled closing_disabled(!can_exit);
            if (cyui::primaryButton(tr("Quit and update").c_str())) {
                try {
                    engine_.apply(latest_, options);
                    exit_ = true;
                } catch (const std::exception& error) { error_ = cymcp::redact_error_message(error.what()); }
            }
        }
    }
    cyui::endModal();
}
} // namespace hub
