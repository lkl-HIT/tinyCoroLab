/**
 * @file mutex.hpp
 * @author JiahuiWang
 * @brief lab4d
 * @version 1.1
 * @date 2025-03-24
 *
 * @copyright Copyright (c) 2025
 *
 */
#pragma once

#include <atomic>
#include <cassert>
#include <coroutine>
#include <type_traits>

#include "coro/comp/mutex_guard.hpp"
#include "coro/detail/types.hpp"
#include "coro/context.hpp"

namespace coro
{
/**
 * @brief Welcome to tinycoro lab4d, in this part you will build the basic coroutine
 * synchronization component----mutex by modifing mutex.hpp and mutex.cpp.
 * Please ensure you have read the document of lab4d.
 *
 * @warning You should carefully consider whether each implementation should be thread-safe.
 *
 * You should follow the rules below in this part:
 *
 * @note The location marked by todo is where you must add code, but you can also add code anywhere
 * you want, such as function and class definitions, even member variables.
 *
 * @note lab4 and lab5 are free designed lab, leave the interfaces that the test case will use,
 * and then, enjoy yourself!
 */

class context;

// TODO[lab4d]: This mutex is an example to make complie success,
// You should delete it and add your implementation, I don't care what you do,
// but keep the member function and construct function's declaration same with example.
class mutex
{
    // Just make lock_guard() compile success
public:    

    struct awaiter: public detail::noop_awaiter{
        awaiter(context& ctx, mutex* mtx)noexcept: m_ctx(ctx),m_mtx(mtx){}
        
        auto await_ready() noexcept -> bool{return false;}

        auto await_suspend(std::coroutine_handle<> h) noexcept -> bool;

        auto await_resume() noexcept -> void{m_ctx.unregister_wait();}

        std::coroutine_handle<> m_coro_handle;
        context& m_ctx;
        mutex* m_mtx;
        awaiter* m_next;
    };

    struct guard_awaiter : public awaiter
    {
        guard_awaiter(context& ctx, mutex* mtx) noexcept : awaiter(ctx,mtx){}
        auto   await_resume() -> detail::lock_guard<mutex> { 
            awaiter::await_resume();
            return detail::lock_guard<mutex>(*m_mtx); //包装了一个引用变量，析构的时候自动通过引用变量调用unlock方法
        }
    };

public:
    mutex() noexcept {}
    ~mutex() noexcept {}

    auto try_lock() noexcept -> bool { return !m_state.exchange(true,std::memory_order_acq_rel); }

    auto lock() noexcept -> awaiter { 
        // m_state.store(true,std::memory_order_acq_rel);
        return awaiter{local_context(),this}; 
    };

    auto unlock() noexcept -> void {
        if(unregister_await()) m_state.store(false,std::memory_order_release);//解锁时候FIFO取出等待协程，如果实在没有就真的解锁
    };

    auto lock_guard() noexcept -> guard_awaiter { return guard_awaiter{local_context(),this}; };

    auto unregister_await() noexcept -> bool;

    auto register_await(awaiter* m_await) noexcept -> bool;

    std::atomic_bool m_state{false};
    std::atomic<awaiter*> m_await_list{nullptr};
};

}; // namespace coro
