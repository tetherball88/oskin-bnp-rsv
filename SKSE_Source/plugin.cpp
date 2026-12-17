#include <Windows.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/spdlog.h>

#include "MenuUI.h"
#include "PluginController.h"

namespace {

void SetupLogging() {
    try {
        auto logDir = SKSE::log::log_directory();
        if (!logDir) return;

        std::filesystem::path logPath = *logDir;
        std::error_code ec;
        if (!std::filesystem::is_directory(logPath, ec)) {
            logPath = logPath.parent_path();
        }
        logPath /= "OSkinBnPRSV.log";

        std::filesystem::create_directories(logPath.parent_path(), ec);

        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logPath.string(), true);
        auto logger = std::make_shared<spdlog::logger>("OSkinBnPRSV", std::move(sink));
        logger->set_level(spdlog::level::info);
        logger->flush_on(spdlog::level::info);
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");

        spdlog::set_default_logger(std::move(logger));
        SKSE::log::info("OSkinBnPRSV v{} loading...", OSKIN_BNP_RSV_VERSION);
    } catch (...) {
    }
}

void OnSKSEMessage(SKSE::MessagingInterface::Message* msg) {
    if (!msg) return;
    try {
        switch (msg->type) {
            case SKSE::MessagingInterface::kPostLoad:
                // Guaranteed to execute BEFORE OSkin.dll scans packs & includes at kDataLoaded!
                oskin_rsv::runtime::PluginController::GetSingleton().OnPostLoad();
                break;

            case SKSE::MessagingInterface::kDataLoaded:
                oskin_rsv::runtime::PluginController::GetSingleton().OnDataLoaded();
                oskin_rsv::ui::RegisterMenu();
                break;

            default:
                break;
        }
    } catch (const std::exception& ex) {
        SKSE::log::error("Unhandled exception in SKSE message handler (type {}): {}", msg->type, ex.what());
    } catch (...) {
        SKSE::log::error("Unhandled unknown exception in SKSE message handler (type {})", msg->type);
    }
}

}  // namespace

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SKSE::Init(skse);
    SetupLogging();

    if (const auto* messaging = SKSE::GetMessagingInterface()) {
        if (!messaging->RegisterListener(OnSKSEMessage)) {
            SKSE::log::error("Failed to register SKSE messaging listener!");
            return false;
        }
    } else {
        SKSE::log::error("SKSE messaging interface unavailable!");
        return false;
    }

    SKSE::log::info("OSkinBnPRSV initialized.");
    return true;
}
