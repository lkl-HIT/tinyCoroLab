#include <algorithm>
#include <mutex>
#include <thread>
#include <vector>

#include "coro/io/io_awaiter.hpp"
#include "coro/scheduler.hpp"
#include "gtest/gtest.h"

#include "spdlog/spdlog.h"
using namespace coro;

/*************************************************************
 *                       pre-definition                      *
 *************************************************************/

using ::coro::io::noop_awaiter;

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

class ContextTest : public ::testing::Test
{
protected:
    void SetUp() override {}

    void TearDown() override {}

    context          m_ctx;
    std::vector<int> m_vec;
};

class ContextRunTaskTest : public ::testing::TestWithParam<int>
{
protected:
    void SetUp() override {}

    void TearDown() override {}

    context          m_ctx;
    std::vector<int> m_vec;
};

class ContextMultiThreadAddTaskTest : public ContextRunTaskTest
{
};

class ContextAddNopIOTest : public ContextRunTaskTest
{
};

class SchedulerSubmitTest : public ContextRunTaskTest
{
};

class SchedulerRunTaskTest : public ::testing::TestWithParam<int>
{
protected:
    void SetUp() override {}

    void TearDown() override {}

    std::vector<int> m_vec;
    std::mutex       m_mtx;
};

class SchedulerAddNopIOTest : public SchedulerRunTaskTest
{
};

task<> func(std::vector<int>& vec, int val)
{
    vec.push_back(val);
    co_return;
}

task<> func_nop(std::vector<int>& vec, int val)
{
    co_await noop_awaiter{};
    vec.push_back(val);
    co_return;
}

task<> mutex_func(std::vector<int>& vec, int val, std::mutex& mtx)
{
    // [DEBUG] 任务开始
    spdlog::info("Task [{}] started. Thread ID: {}", val, spdlog::details::os::thread_id());

    // [DEBUG] 尝试获取锁
    spdlog::info("Task [{}] waiting for mutex...", val);
    
    mtx.lock();
    
    // [DEBUG] 获取锁成功，进入临界区
    spdlog::info("Task [{}] acquired mutex. Pushing back value.", val);
    
    vec.push_back(val);
    
    // [DEBUG] 准备释放锁
    spdlog::info("Task [{}] releasing mutex.", val);
    
    mtx.unlock();
    
    // [DEBUG] 任务结束
    spdlog::info("Task [{}] finished.", val);
    
    co_return;
}

task<> mutex_func_nop(std::vector<int>& vec, int val, std::mutex& mtx)
{
    co_await noop_awaiter{};
    mtx.lock();
    vec.push_back(val);
    mtx.unlock();
    co_return;
}

task<> submit_scheduler_func(std::vector<int>& vec, int id)
{
    if (id == 0)
    {
        co_return;
    }
    vec.push_back(id);
    submit_to_scheduler(submit_scheduler_func(vec, id - 1));
    co_return;
}

/*************************************************************
 *                          tests                            *
 *************************************************************/

TEST_F(ContextTest, InitState)
{
    m_ctx.init();

    // ASSERT_TRUE(m_ctx.empty_wait_task());
    ASSERT_EQ(m_ctx.get_ctx_id(), local_context().get_ctx_id());

    m_ctx.deinit();
}

TEST_F(ContextTest, AddRegisterWait)
{
    m_ctx.init();

    m_ctx.register_wait();
    // ASSERT_FALSE(m_ctx.empty_wait_task());
    m_ctx.unregister_wait();
    // ASSERT_TRUE(m_ctx.empty_wait_task());

    m_ctx.register_wait(0);
    // ASSERT_TRUE(m_ctx.empty_wait_task());

    m_ctx.deinit();
}

TEST_F(ContextTest, SubmitTask)
{
    m_ctx.init();

    auto task = func(m_vec, 1);
    m_ctx.submit_task(task);

    m_ctx.deinit();
}

TEST_F(ContextTest, SubmitMoveTask)
{
    m_ctx.init();

    auto task   = func(m_vec, 1);
    auto handle = task.handle();
    m_ctx.submit_task(std::move(task));

    m_ctx.deinit();
    handle.destroy();
}

TEST_P(ContextRunTaskTest, RunTask)
{
    const int task_num = GetParam();//当task_num为10的时候失败了

    for (int i = 0; i < task_num; i++)
    {
        m_ctx.submit_task(func(m_vec, i));
    }

    m_ctx.start();
    // m_ctx.notify_stop();//取消这里的注释呢-马上停止就不工作了啊，当然不行
    m_ctx.join();//这里卡住了，如果工作结束了的话，contex的工作线程一直卡在submit_poll，得唤醒啊
                //看来join也是容易发生死锁的--解决方法，执行完任务后再对io进行判断-是否退出
    ASSERT_EQ(m_vec.size(), task_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < task_num; i++)
    {
        ASSERT_EQ(m_vec[i], i);
    }
}

INSTANTIATE_TEST_SUITE_P(ContextRunTaskTests, ContextRunTaskTest, ::testing::Values(1, 10, 100, 10000));

TEST_P(ContextMultiThreadAddTaskTest, MultiThreadAddTask)
{
    const int thread_num = GetParam();

    std::vector<std::thread> vec;
    for (int i = 0; i < thread_num; i++)
    {
        vec.push_back(std::thread([&, i]() { m_ctx.submit_task(func(m_vec, i)); }));
    }
    for (int i = 0; i < thread_num; i++)
    {
        vec[i].join();
    }

    m_ctx.start();
    // m_ctx.notify_stop();
    m_ctx.join();

    ASSERT_EQ(m_vec.size(), thread_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < thread_num; i++)
    {
        ASSERT_EQ(m_vec[i], i);
    }
}

INSTANTIATE_TEST_SUITE_P(
    ContextMultiThreadAddTaskTests, ContextMultiThreadAddTaskTest, ::testing::Values(1, 10, 100, 1000));

TEST_P(ContextAddNopIOTest, AddNopIO)
{
    const int task_num = GetParam();

    for (int i = 0; i < task_num; i++)
    {
        m_ctx.submit_task(func_nop(m_vec, i));
    }

    m_ctx.start();
    // m_ctx.notify_stop();
    m_ctx.join();

    ASSERT_EQ(m_vec.size(), task_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < task_num; i++)
    {
        ASSERT_EQ(m_vec[i], i);
    }
}

INSTANTIATE_TEST_SUITE_P(ContextAddNopIOTests, ContextAddNopIOTest, ::testing::Values(1, 10, 100, 10000));

TEST_P(SchedulerRunTaskTest, RunTask)
{
    // 1. 设置日志格式：[时间] [日志级别] [线程ID] 消息
    spdlog::set_pattern("[%H:%M:%S.%e] [%^%l%$] [thread %t] %v");
    // 2. 设置在 info 级别就立即刷新缓冲区，防止程序崩溃时日志丢失
    spdlog::flush_on(spdlog::level::info); 
    spdlog::info("---------------- TEST START ----------------");


    const int task_num = GetParam();
    spdlog::info("RunTask with task_num = {}", task_num);


    scheduler::init();
    spdlog::info("Scheduler initialized.");

    for (int i = 0; i < task_num; i++)
    {
        submit_to_scheduler(mutex_func(m_vec, i, m_mtx));

        spdlog::info("Submitting task [{}] to scheduler", i);
    }

    spdlog::info("Starting scheduler loop...");
    scheduler::loop();

    ASSERT_EQ(m_vec.size(), task_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < task_num; i++)
    {
        ASSERT_EQ(m_vec[i], i);
    }
}

INSTANTIATE_TEST_SUITE_P(SchedulerRunTaskTests, SchedulerRunTaskTest, ::testing::Values(1, 10, 100, 10000));

TEST_P(SchedulerSubmitTest, SubmitToScheduler)
{
    
    const int task_num = GetParam();
    scheduler::init();

    submit_to_scheduler(submit_scheduler_func(m_vec, task_num));

    scheduler::loop();

    ASSERT_EQ(m_vec.size(), task_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < task_num; i++)
    {
        ASSERT_EQ(m_vec[i], i + 1);
    }
}

INSTANTIATE_TEST_SUITE_P(SchedulerSubmitTests, SchedulerSubmitTest, ::testing::Values(1, 10, 100, 10000));

TEST_P(SchedulerAddNopIOTest, AddNopIO)
{
    const int task_num = GetParam();
    scheduler::init();

    for (int i = 0; i < task_num; i++)
    {
        submit_to_scheduler(mutex_func_nop(m_vec, i, m_mtx));
    }

    scheduler::loop();

    ASSERT_EQ(m_vec.size(), task_num);
    std::sort(m_vec.begin(), m_vec.end());
    for (int i = 0; i < task_num; i++)
    {
        ASSERT_EQ(m_vec[i], i);
    }
}

INSTANTIATE_TEST_SUITE_P(SchedulerAddNopIOTests, SchedulerAddNopIOTest, ::testing::Values(1, 10, 100, 10000));
