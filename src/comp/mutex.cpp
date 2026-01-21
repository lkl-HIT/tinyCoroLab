#include "coro/comp/mutex.hpp"
#include "coro/scheduler.hpp"

namespace coro
{
// TODO[lab4d] : Add codes if you need
    auto mutex::awaiter::await_suspend(std::coroutine_handle<> h) noexcept -> bool{
        m_coro_handle = h;
        m_ctx.register_wait();
        return m_mtx->register_await(this);
    }

    auto mutex::unregister_await() noexcept -> bool{
        awaiter* old_value = nullptr;
        do
        {
            old_value = m_await_list.load(std::memory_order_acquire);
            if(!old_value) return true;
        } while (!m_await_list.compare_exchange_weak(old_value,old_value->m_next,std::memory_order_release));
        old_value->m_ctx.submit_task(old_value->m_coro_handle);
        return false;
    }

    auto mutex::register_await(awaiter* m_await) noexcept -> bool{
        awaiter* old_value = nullptr;
        if(!m_state.exchange(true,std::memory_order_acquire))//先锁了再说
            return false;//拿到锁了，不用挂起了
        do
        {
            old_value = m_await_list.load(std::memory_order_acquire);
            m_await->m_next = old_value;

        } while (!m_await_list.compare_exchange_weak(old_value,m_await,std::memory_order_release));
        
        return true;
    }
}; // namespace coro