#include <memory>

#include "log_handle.h"


namespace xyzlog {

class LogFactory {
 public:
  static LogFactory& GetInstance() {
    static LogFactory log_factory;
    return log_factory;
  }

  void SetLogHandle(std::shared_ptr<LogHandle> log_handle_ptr) {
    log_handle_ptr_ = std::move(log_handle_ptr);
  }

  std::shared_ptr<LogHandle> GetLogHandle() { return log_handle_ptr_; }

 private:
  LogFactory() = default;

 private:
  std::shared_ptr<LogHandle> log_handle_ptr_;
};
}  // namespace xyzlog

#define LOG_FACTORY xyzlog::LogFactory::GetInstance()

#define LOG_HANDLE LOG_FACTORY.GetLogHandle()

#define EXT_LOGGER_INIT(handle) LOG_FACTORY.SetLogHandle(handle)

#ifndef LOGGER_ACTIVE_LEVEL
#define LOGGER_ACTIVE_LEVEL LOGGER_LEVEL_TRACE
#endif

#define LOGGER_CALL(handle, level, ...)                                        \
  if (handle) {                                                                \
    (handle)->Log(level, xyzlog::SourceLocation{__FILE__, __LINE__, __func__}, \
                  __VA_ARGS__);                                                \
  }

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_TRACE
#define LOG_LOGGER_TRACE(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kTrace, __VA_ARGS__)
#define EXT_LOG_TRACE(...) LOG_LOGGER_TRACE(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_TRACE(handle, ...) (void)0
#define EXT_LOG_TRACE(...) (void)0
#endif

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_DEBUG
#define LOG_LOGGER_DEBUG(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kDebug, __VA_ARGS__)
#define EXT_LOG_DEBUG(...) LOG_LOGGER_DEBUG(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_DEBUG(handle, ...) (void)0
#define EXT_LOG_DEBUG(...) (void)0
#endif

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_INFO
#define LOG_LOGGER_INFO(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kInfo, __VA_ARGS__)
#define EXT_LOG_INFO(...) LOG_LOGGER_INFO(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_INFO(handle, ...) (void)0
#define EXT_LOG_INFO(...) (void)0
#endif

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_WARN
#define LOG_LOGGER_WARN(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kWarn, __VA_ARGS__)
#define EXT_LOG_WARN(...) LOG_LOGGER_WARN(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_WARN(handle, ...) (void)0
#define EXT_LOG_WARN(...) (void)0
#endif

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_ERROR
#define LOG_LOGGER_ERROR(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kError, __VA_ARGS__)
#define EXT_LOG_ERROR(...) LOG_LOGGER_ERROR(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_ERROR(handle, ...) (void)0
#define EXT_LOG_ERROR(...) (void)0
#endif

#if LOGGER_ACTIVE_LEVEL <= LOGGER_LEVEL_CRITICAL
#define LOG_LOGGER_CRITICAL(handle, ...) \
  LOGGER_CALL(handle, xyzlog::LogLevel::kFatal, __VA_ARGS__)
#define EXT_LOG_CRITICAL(...) LOG_LOGGER_CRITICAL(LOG_HANDLE, __VA_ARGS__)
#else
#define LOG_LOGGER_CRITICAL(handle, ...) (void)0
#define EXT_LOG_CRITICAL(...) (void)0
#endif

#define EXT_LOG_FLUSH()  \
  if (LOG_HANDLE) {      \
    LOG_HANDLE->Flush(); \
  }
