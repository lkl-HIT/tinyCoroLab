#include "coro/comp/condition_variable.hpp"
#include "coro/scheduler.hpp"

namespace coro
{
// TODO[lab5b] : Add codes if you need
    auto condition_variable::cv_awaiter::await_suspend(std::coroutine_handle<> handle) noexcept -> bool
    {
        m_coro_handle = handle; // 保存当前协程句柄便于之后恢复
        return register_lock();
    }

    auto condition_variable::cv_awaiter::register_lock() noexcept -> bool{
        //和c++的条件变量不同，先考虑条件谓词再上锁？-会不会bug
        if(m_cond && m_cond()){
            return false;
        }

        m_ctx.register_wait(!m_suspend_state);
        m_suspend_state = true;

        register_cv();

        m_mtx->unlock();//协程陷入suspend之前先释放锁
        return true;
    }

    auto condition_variable::cv_awaiter::register_cv() noexcept -> void{
        
    }
} // namespace coro
