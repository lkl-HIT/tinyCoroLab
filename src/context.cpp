#include "coro/context.hpp"
#include "coro/scheduler.hpp"

namespace coro
{
context::context() noexcept
{
    m_id = ginfo.context_id.fetch_add(1, std::memory_order_relaxed);
}

auto context::init() noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_engine.init();
    linfo.ctx = this;
    // linfo.egn = &m_engine;
}

auto context::deinit() noexcept -> void
{
    // TODO[lab2b]: Add you codes
    linfo.ctx = nullptr;
    m_engine.deinit();
}

auto context::start() noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_job = make_unique<jthread>(
        [this](stop_token token)
        {
            this->init();//先塞任务再init
            if(!(this->m_stop_cb)){
                m_stop_cb = [&](){m_job->request_stop();};
            }
            this->run(token);
            this->deinit();
        });
}

auto context::notify_stop() noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_job->request_stop();
    m_engine.wakeup();
}

auto context::submit_task(std::coroutine_handle<> handle) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_engine.submit_task(handle);
}

auto context::register_wait(int register_cnt) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_refcnt.fetch_add(size_t(register_cnt),std::memory_order_acq_rel);
}

auto context::unregister_wait(int register_cnt) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    m_refcnt.fetch_sub(register_cnt,std::memory_order_acq_rel);
}

//工作线程必须要定期检查stop_token
auto context::run(stop_token token) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    while (!token.stop_requested())
    {
        process_work();
        if(empty_wait_task()){//执行完任务判断io和task
            if(!m_engine.ready())
                m_stop_cb();
            else
                continue;
        }
        poll_work();
    }

    
}

auto context::process_work() noexcept->void{
        auto num = m_engine.num_task_schedule();
        for(int i=0;i < num;i++)
            m_engine.exec_one_task();
}

}; // namespace coro