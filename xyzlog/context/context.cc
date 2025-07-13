#include "context.h"

#include "executor.h"


namespace xyzlog {
namespace ctx {

class Context::ExecutorManager {
 public:
  ExecutorManager() = default;
  ~ExecutorManager() = default;

  Executor* GetExecutor() { return &executor_; }

  TaskRunnerTag NewTaskRunner(TaskRunnerTag tag) {
    return executor_.AddTaskRunner(tag);
  }

 private:
  Executor executor_;
};

Context::Context() : executor_manager_(std::make_unique<ExecutorManager>()) {}

Context::~Context() = default;

Executor* Context::GetExecutor() { return executor_manager_->GetExecutor(); }

TaskRunnerTag Context::NewTaskRunner(TaskRunnerTag tag) {
  return executor_manager_->NewTaskRunner(tag);
}

}  // namespace ctx
}  // namespace xyzlog