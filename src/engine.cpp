#include "coro/engine.hpp"
#include "coro/io/io_info.hpp"
#include "coro/task.hpp"

namespace coro::detail
{
using std::memory_order_relaxed;

auto engine::init() noexcept -> void
{
    // TODO[lab2a]: Add you codes
    m_upxy.init(config::kQueCap);

    linfo.egn = this;
}

auto engine::deinit() noexcept -> void
{
    // TODO[lab2a]: Add you codes
    m_upxy.deinit();
    m_pending_io_cnt = 0;
    m_running_io_cnt = 0;
    m_task_sche = 0;
}

auto engine::ready() noexcept -> bool
{
    // TODO[lab2a]: Add you codes
    
    return m_task_sche.load(std::memory_order_relaxed);
}

auto engine::get_free_urs() noexcept -> ursptr
{
    // TODO[lab2a]: Add you codes
    return m_upxy.get_free_sqe();;
}

auto engine::num_task_schedule() noexcept -> size_t
{
    // TODO[lab2a]: Add you codes
    return m_task_sche;
}

auto engine::schedule() noexcept -> coroutine_handle<>
{
    // TODO[lab2a]: Add you codes
    // std::lock_guard<std::mutex> lock(task_queue_lock);

    // if(m_task_queue.was_empty())
    //     return nullptr;
    
    coroutine_handle<> handle;
    if(m_task_queue.try_pop(handle)){
        m_task_sche.fetch_sub(1,std::memory_order_relaxed);
        return handle;
    }
        
    else
        return nullptr;
    // return {};
}

auto engine::submit_task(coroutine_handle<> handle) noexcept -> void
{
    // TODO[lab2a]: Add you codes
    // std::lock_guard<std::mutex> lock(task_queue_lock);
    assert(handle != nullptr && "engine get nullptr task handle");
    m_task_queue.push(handle);
    m_task_sche.fetch_add(1,std::memory_order_relaxed);
    wakeup();//唤醒
}

auto engine::exec_one_task() noexcept -> void
{
    auto coro = schedule();
    if(coro){
        coro.resume();
        if (coro.done())//协程已经运行到了co_return并停留在了final_suspend
        {
            clean(coro);
        }
    }
    
}

auto engine::handle_cqe_entry(urcptr cqe) noexcept -> void
{
    auto data = reinterpret_cast<io::detail::io_info*>(io_uring_cqe_get_data(cqe));//从io_info中获取信息，所有io事件共享同样的io_info信息
    if(data && data->cb){
        data->cb(data, cqe->res);
    }
}

auto engine::poll_submit() noexcept -> void
{
    // TODO[lab2a]: Add you codes
    m_upxy.submit();//先提交
    size_t pending = m_pending_io_cnt.exchange(0,std::memory_order_relaxed);
    m_running_io_cnt.fetch_add(pending,std::memory_order_relaxed);

    int count = m_upxy.peek_batch_cqe(m_urc.data(), config::kQueCap);

    //没有完成事件且任务队列为空->睡大觉
    if(count == 0 && !ready()){
        m_upxy.wait_eventfd();//阻塞等待io事件完成或提交了task

        count = m_upxy.peek_batch_cqe(m_urc.data(), config::kQueCap);
    }

    for(int i=0;i < count;i++){
        urcptr cqe = m_urc[i];
        handle_cqe_entry(cqe);
        m_upxy.seen_cqe_entry(cqe);
        m_running_io_cnt.fetch_sub(1, std::memory_order_relaxed);
    }
}

auto engine::add_io_submit() noexcept -> void
{
    // TODO[lab2a]: Add you codes
    m_pending_io_cnt.fetch_add(1,std::memory_order_relaxed);
}

auto engine::empty_io() noexcept -> bool
{
    // TODO[lab2a]: Add you codes
    return m_pending_io_cnt==0 && m_running_io_cnt==0;
}
}; // namespace coro::detail
