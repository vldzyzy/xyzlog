#include "decode_formatter.h"

#include <fmt/chrono.h>
#include <fmt/format.h>

#include <chrono>
#include <string>

#include "log_msg.h"

/**
 * @brief EffectiveMsg custom pattern
 *
 * %l log_level
 * %D timestamp date
 * %S timestamp seconds
 * %M timestamp milliseconds
 * %O original timestamp
 * %p process_id
 * %t thread_id
 * %# line
 * %F file_name
 * %f func_name
 * %v log_info
 *
 * such as: [%l][%D:%M][%p:%t][%F:%f:%#]%v
 */

const char* GetLevelStr(int32_t level) {
  switch (level) {
    case 0:
      return "V";
    case 1:
      return "D";
    case 2:
      return "I";
    case 3:
      return "W";
    case 4:
      return "E";
    case 5:
      return "F";
    default:
      return "U";
  }
}

void SimpleFormatter::SetPattern(std::string pattern) {
  pattern_ = std::move(pattern);
}

void SimpleFormatter::Format(const EffectiveMsg& msg, std::string& dest) const {
  fmt::memory_buffer buf;
  auto time_point = std::chrono::system_clock::time_point(
      std::chrono::milliseconds(msg.timestamp()));
  auto seconds_tp = std::chrono::floor<std::chrono::seconds>(time_point);
  auto fractional_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
      time_point - seconds_tp);
  std::time_t time_t_seconds = std::chrono::system_clock::to_time_t(seconds_tp);
  for (auto it = pattern_.begin(); it != pattern_.end(); ++it) {
    if (*it == '%') {
      if (++it == pattern_.end()) {
        buf.push_back('%');
        break;
      }
      switch (*it) {
        case 'l':
          fmt::format_to(std::back_inserter(buf), "{}",
                         GetLevelStr(msg.level()));
          break;
        case 'D': {
          fmt::format_to(std::back_inserter(buf), "{:%Y-%m-%d}",
                         fmt::localtime(time_t_seconds));
          break;
        }
        case 'S': {
          fmt::format_to(std::back_inserter(buf), "{:%H:%M:%S}",
                         fmt::localtime(time_t_seconds));
          break;
        }
        case 'M': {
          fmt::format_to(std::back_inserter(buf), "{:%H:%M:%S}.{:03d}",
                         fmt::localtime(time_t_seconds), fractional_ms.count());
          break;
        }
        case 'O':
          fmt::format_to(std::back_inserter(buf), "{}", msg.timestamp());
          break;
        case 'p':
          fmt::format_to(std::back_inserter(buf), "{}", msg.pid());
          break;
        case 't':
          fmt::format_to(std::back_inserter(buf), "{}", msg.tid());
          break;
        case '#':
          fmt::format_to(std::back_inserter(buf), "{}", msg.line());
          break;
        case 'F':
          fmt::format_to(std::back_inserter(buf), "{}", msg.file_name());
          break;
        case 'f':
          fmt::format_to(std::back_inserter(buf), "{}", msg.func_name());
          break;
        case 'v':
          fmt::format_to(std::back_inserter(buf), "{}", msg.log_info());
          break;
        case '%':
          buf.push_back('%');
          break;
        default:
          buf.push_back('%');
          buf.push_back(*it);
          break;
      }
    } else {
      buf.push_back(*it);
    }
  }
  dest.append(buf.data(), buf.size());
}