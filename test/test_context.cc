#include "gtest/gtest.h"
#include "context/context.h"
#include <future>
#include <atomic>
#include <chrono>
#include <thread>
#include <iostream>

// --- 模块 1: ThreadPool 基础功能测试 ---

// 测试 ThreadPool 的基本生命周期和任务执行
TEST(ThreadPoolTest, BasicLifecycleAndTaskExecution) {
    std::promise<void> promise;
    auto future = promise.get_future();
    
    // 创建一个包含2个线程的线程池
    xyzlog::ctx::ThreadPool pool(2);
    
    // RunTask 用于提交无返回值的任务
    pool.RunTask([&promise]() {
        promise.set_value();
    });

    // 验证任务是否被执行
    ASSERT_EQ(future.wait_for(std::chrono::seconds(1)), std::future_status::ready);

    // RunRetTask 用于提交有返回值的任务
    auto ret_future = pool.RunRetTask([]() { return 123; });
    EXPECT_EQ(ret_future.get(), 123);
}

// 测试 ThreadPool 的停止和重启功能
TEST(ThreadPoolTest, StopAndRestart) {
    xyzlog::ctx::ThreadPool pool(1);
    std::atomic<int> counter = 0;

    // 停止线程池
    pool.Stop();

    // 此时提交的任务不应被执行
    pool.RunTask([&counter]() { counter++; });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(counter.load(), 0);

    // 重新启动线程池
    pool.Start();
    
    std::promise<void> promise;
    auto future = promise.get_future();
    
    // 再次提交任务，这次应该被执行
    pool.RunTask([&counter, &promise]() {
        counter++;
        promise.set_value();
    });

    future.wait_for(std::chrono::seconds(1));
    EXPECT_EQ(counter.load(), 1);
}

// 测试停止线程池时，队列中的任务是否被清空
TEST(ThreadPoolTest, TasksAreClearedOnStop) {
    xyzlog::ctx::ThreadPool pool(1);
    std::atomic<int> counter = 0;

    // 提交一个长时间任务，阻塞工作线程
    pool.RunTask([](){ std::this_thread::sleep_for(std::chrono::milliseconds(200)); });
    
    // 提交多个后续任务
    for(int i = 0; i < 10; ++i) {
        pool.RunTask([&counter](){ counter++; });
    }

    // 立即停止线程池，此时队列中的任务应被丢弃
    pool.Stop();

    // 验证计数器未增加
    EXPECT_EQ(counter.load(), 0);
}


// --- 模块 2: Executor 及其内部组件测试 ---

class ExecutorComprehensiveTest : public ::testing::Test {
protected:
    static xyzlog::ctx::TaskRunnerTag GetNextTag() {
        static std::atomic<xyzlog::ctx::TaskRunnerTag> next_tag_{200};
        return next_tag_++;
    }
};

// 测试 ExecutorTimer 的延迟任务，包括零延迟
TEST_F(ExecutorComprehensiveTest, ExecutorTimer_DelayedTask) {
    auto tag = GetNextTag();
    NEW_TASK_RUNNER(tag);
    
    // 测试正常延迟
    std::promise<void> promise_delayed;
    auto future_delayed = promise_delayed.get_future();
    auto start_time = std::chrono::high_resolution_clock::now();
    EXECUTOR->PostDelayedTask(tag, [&]{ promise_delayed.set_value(); }, std::chrono::milliseconds(100));
    future_delayed.wait();
    auto duration = std::chrono::high_resolution_clock::now() - start_time;
    EXPECT_GE(duration, std::chrono::milliseconds(80)); // 允许少量误差

    // 测试零延迟（应尽快执行）
    std::promise<void> promise_zero_delay;
    auto future_zero_delay = promise_zero_delay.get_future();
    EXECUTOR->PostDelayedTask(tag, [&]{ promise_zero_delay.set_value(); }, std::chrono::milliseconds(0));
    auto status = future_zero_delay.wait_for(std::chrono::milliseconds(100));
    EXPECT_EQ(status, std::future_status::ready);
}

// 测试 ExecutorTimer 的重复任务，包括单次和多次重复
TEST_F(ExecutorComprehensiveTest, ExecutorTimer_RepeatedTask) {
    auto tag = GetNextTag();
    NEW_TASK_RUNNER(tag);
    std::atomic<int> counter{0};

    // 测试重复5次
    const int repeat_count = 5;
    auto task_id = EXECUTOR->PostRepeatedTask(tag, [&]{ counter++; }, std::chrono::milliseconds(100), repeat_count);
    std::this_thread::sleep_for(std::chrono::milliseconds(100 * (repeat_count + 2)));
    EXPECT_EQ(counter.load(), repeat_count);
    EXECUTOR->CancelRepeatedTask(task_id); // 清理

    // 重置计数器，测试仅重复1次
    counter = 0;
    task_id = EXECUTOR->PostRepeatedTask(tag, [&]{ counter++; }, std::chrono::milliseconds(200), 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    EXPECT_EQ(counter.load(), 1);
    EXECUTOR->CancelRepeatedTask(task_id);
}

// 测试 ExecutorTimer 的取消功能
TEST_F(ExecutorComprehensiveTest, ExecutorTimer_CancelRepeatedTask) {
    auto tag = GetNextTag();
    NEW_TASK_RUNNER(tag);
    std::atomic<int> counter{0};

    auto task_id = POST_REPEATED_TASK(tag, [&]{ counter++; }, std::chrono::milliseconds(20), 20);
    std::this_thread::sleep_for(std::chrono::milliseconds(70)); // 让它运行几次
    
    // 取消任务
    EXECUTOR->CancelRepeatedTask(task_id);
    int count_after_cancel = counter.load();
    EXPECT_GT(count_after_cancel, 1);
    EXPECT_LT(count_after_cancel, 20);

    // 等待更长时间，确保任务已停止
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_EQ(counter.load(), count_after_cancel);

    // 测试取消一个已完成的任务（不应产生任何副作用）
    auto task_id_finished = EXECUTOR->PostRepeatedTask(tag, []{}, std::chrono::milliseconds(1), 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    EXPECT_NO_THROW(EXECUTOR->CancelRepeatedTask(task_id_finished));
}

// 测试 ExecutorContext 的 TaskRunner tag 冲突处理
TEST_F(ExecutorComprehensiveTest, ExecutorContext_TaskRunnerTagCollision) {
    auto tag = GetNextTag();
    
    // 第一次添加，应返回原始 tag
    auto returned_tag1 = EXECUTOR->AddTaskRunner(tag);
    EXPECT_EQ(returned_tag1, tag);

    // 第二次使用相同的 tag 添加，应返回一个不同的新 tag
    auto returned_tag2 = EXECUTOR->AddTaskRunner(tag);
    EXPECT_NE(returned_tag2, tag);

    // 验证原始 tag 的 runner 仍然可用
    std::promise<void> promise_original;
    auto future_original = promise_original.get_future();
    EXECUTOR->PostTask(tag, [&]{ promise_original.set_value(); });
    EXPECT_EQ(future_original.wait_for(std::chrono::seconds(1)), std::future_status::ready);

    // 验证新 tag 的 runner 也可用
    std::promise<void> promise_new;
    auto future_new = promise_new.get_future();
    EXECUTOR->PostTask(returned_tag2, [&]{ promise_new.set_value(); });
    EXPECT_EQ(future_new.wait_for(std::chrono::seconds(1)), std::future_status::ready);
}


// --- 模块 3: Context 及便捷宏测试 ---

// 测试 Context::GetInstance 是否返回单例
TEST(ContextTest, IsSingleton) {
    auto instance1 = xyzlog::ctx::Context::GetInstance(); //
    auto instance2 = xyzlog::ctx::Context::GetInstance(); //
    ASSERT_EQ(instance1, instance2);
}

// 宏的端到端测试，确保它们能正确工作
TEST(ContextTest, MacrosEndToEnd) {
    const auto tag = 404; // 使用一个唯一的tag
    
    // 测试 NEW_TASK_RUNNER
    auto returned_tag = NEW_TASK_RUNNER(tag);
    EXPECT_EQ(returned_tag, tag);

    std::atomic<int> counter{0};
    
    // 测试 POST_TASK
    POST_TASK(tag, [&]{ counter++; });

    // 测试 WAIT_TASK_IDLE
    WAIT_TASK_IDLE(tag);
    EXPECT_EQ(counter.load(), 1);

    // 测试 POST_REPEATED_TASK
    auto task_id = POST_REPEATED_TASK(tag, [&]{ counter++; }, std::chrono::milliseconds(10), 3);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_EQ(counter.load(), 4); // 1 (initial) + 3 (repeated)

    EXECUTOR->CancelRepeatedTask(task_id);
}