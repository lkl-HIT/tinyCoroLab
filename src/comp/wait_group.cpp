#include "coro/comp/wait_group.hpp"
#include "coro/scheduler.hpp"

namespace coro
{
// TODO[lab4c] : Add codes if you need
    auto wait_group::awaiter::await_suspend(std::coroutine_handle<> h) noexcept->bool{
        m_coro_handle = h;
        m_ctx.register_wait();
        if(m_wg->m_count.load(std::memory_order_acquire)==0)
            return false;
        return m_wg->register_await(this);
    }

    auto wait_group::register_await(awaiter* await) noexcept -> bool{
        awaiter* old_value = nullptr;
        do
        {
            old_value = m_state.load(std::memory_order_acquire);
            await->m_next = old_value;
            /* code */
        } while (!m_state.compare_exchange_weak(old_value,await,std::memory_order_release));
        return true;
    }

    // auto wait_group::awaiter::await_resume() noexcept->void{
    //     m_ctx.submit_task(m_coro_handle);
    // }

    auto wait_group::done() noexcept -> void {
        if(m_count.fetch_sub(1,std::memory_order_acq_rel) <= 1)//
            resume(m_state);
    }

    auto wait_group::resume(awaiter* await) noexcept->void{
        while(await){
            await->m_ctx.submit_task(await->m_coro_handle);
            await = await->m_next;
        }
    }
}; // namespace coro
