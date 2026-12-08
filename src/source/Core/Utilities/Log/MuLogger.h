#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>

namespace mu::log
{
// targetSinks get every line the file gets, the ones logged before Init included (TargetLogSinks.h).
void Init(const std::filesystem::path& logDirectory = {}, std::vector<spdlog::sink_ptr> targetSinks = {});
void Shutdown();
std::shared_ptr<spdlog::logger> Get(const std::string& name);
// The last error lines any logger wrote after Init (at most five), oldest first, as "[logger] message":
// for a fatal error's message box, where the player can't be asked to open MuError.log.
std::vector<std::string> RecentErrors();

inline volatile int g_errorReportFd = -1;
} // namespace mu::log

#define MU_LOG_TRACE(logger, ...) SPDLOG_LOGGER_TRACE((logger), __VA_ARGS__)
#define MU_LOG_DEBUG(logger, ...) SPDLOG_LOGGER_DEBUG((logger), __VA_ARGS__)
#define MU_LOG_INFO(logger, ...) SPDLOG_LOGGER_INFO((logger), __VA_ARGS__)
#define MU_LOG_WARN(logger, ...) SPDLOG_LOGGER_WARN((logger), __VA_ARGS__)
#define MU_LOG_ERROR(logger, ...) SPDLOG_LOGGER_ERROR((logger), __VA_ARGS__)
#define MU_LOG_CRITICAL(logger, ...) SPDLOG_LOGGER_CRITICAL((logger), __VA_ARGS__)
