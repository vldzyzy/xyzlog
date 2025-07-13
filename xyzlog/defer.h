#pragma once

#include <functional>

namespace xyzlog {

class ExecuteOnScopeExit {
 public:
  template <typename F, typename... Args>
  ExecuteOnScopeExit(F&& f, Args&&... args)
      : func_(std::bind(std::forward<F>(f), std::forward<Args>(args)...)) {}

  ~ExecuteOnScopeExit() {
    if (func_) {
      func_();
    }
  }

  ExecuteOnScopeExit(ExecuteOnScopeExit&&) = delete;

 private:
  std::function<void()> func_;
};
}  // namespace xyzlog

#define CONCAT(a, b) a##b
#define MAKE_DEFER(line) xyzlog::ExecuteOnScopeExit CONCAT(defer, line) = [&]()

#define DEFER MAKE_DEFER(__LINE__)
