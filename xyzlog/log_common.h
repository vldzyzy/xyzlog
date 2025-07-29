#pragma once

#include <fmt/format.h>

#include <cstring>
#include <string>


#define LOGGER_LEVEL_TRACE 0
#define LOGGER_LEVEL_DEBUG 1
#define LOGGER_LEVEL_INFO 2
#define LOGGER_LEVEL_WARN 3
#define LOGGER_LEVEL_ERROR 4
#define LOGGER_LEVEL_CRITICAL 5
#define LOGGER_LEVEL_OFF 6

namespace xyzlog {

using StringView = std::string_view;
using MemoryBuf = std::string;

template <typename... Args>
using FormatString = fmt::format_string<Args...>;

template <typename T>
using remove_cvref_t =
    typename std::remove_cv_t<typename std::remove_reference_t<T>>;

template <typename T, typename Char = char>
struct is_convertible_to_basic_format_string
    : public std::integral_constant<
          bool, std::is_convertible_v<T, fmt::basic_string_view<Char>> ||
                    std::is_same_v<remove_cvref_t<T>,
                                   fmt::runtime_format_string<Char>>> {};

template <typename T, typename Char = char>
constexpr bool is_convertible_to_basic_format_string_v =
    is_convertible_to_basic_format_string<T, Char>::value;

template <typename T>
struct is_convertible_to_any_format_string
    : std::integral_constant<
          bool, is_convertible_to_basic_format_string_v<T, char> ||
                    is_convertible_to_basic_format_string_v<T, wchar_t>> {};

template <typename T>
constexpr bool is_convertible_to_any_format_string_v =
    is_convertible_to_any_format_string<T>::value;

enum class LogLevel {
  kTrace = LOGGER_LEVEL_TRACE,
  KDebug = LOGGER_LEVEL_DEBUG,
  kInfo = LOGGER_LEVEL_INFO,
  kWarn = LOGGER_LEVEL_WARN,
  kError = LOGGER_LEVEL_ERROR,
  KFatal = LOGGER_LEVEL_CRITICAL,
  kOff = LOGGER_LEVEL_OFF
};

#define LOGGER_ACTIVE_LEVEL LOGGER_LEVEL_TRACE

struct SourceLocation {
  constexpr SourceLocation() = default;
  SourceLocation(StringView file_name_in, int32_t line_in,
                 StringView func_name_in)
      : file_name(file_name_in), line(line_in), func_name(func_name_in) {
    if (!file_name.empty()) {
      size_t pos = file_name.rfind('/');
      if (pos != StringView::npos) {
        file_name = file_name.substr(pos + 1);
      } else {
        pos = file_name.rfind('\\');
        if (pos != StringView::npos) {
          file_name = file_name.substr(pos + 1);
        }
      }
    }
  }

  StringView file_name;
  int32_t line{0};
  StringView func_name;
};

}  // namespace xyzlog