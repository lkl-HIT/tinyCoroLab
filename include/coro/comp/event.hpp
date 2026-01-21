/**
 * @file event.hpp
 * @author JiahuiWang
 * @brief lab4a
 * @version 1.1
 * @date 2025-03-24
 *
 * @copyright Copyright (c) 2025
 *
 */
#pragma once
#include <atomic>
#include <coroutine>
#include <vector>
#include <mutex>

#include "coro/attribute.hpp"
#include "coro/concepts/awaitable.hpp"
#include "coro/context.hpp"
#include "coro/detail/container.hpp"
#include "coro/detail/types.hpp"


namespace coro
{
/**
 * @brief Welcome to tinycoro lab4a, in this part you will build the basic coroutine
 * synchronization component - event by modifing event.hpp and event.cpp. Please ensure
 * you have read the document of lab4a.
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

namespace detail
{
// TODO[lab4a]: Add code that you don't want to use externally in namespace detail
}; // namespace detail

// TODO[lab4a]: This event is an example to make complie success,
// You should delete it and add your implementation, I don't care what you do,
// but keep the function set() and wait()'s declaration same with example.
//实现基本的转移逻辑

// using awaiter_ptr = 

class event_base
{
public:    
    struct awaiter_base{
        awaiter_base(context& ctx, event_base* ev):m_ctx(ctx),m_ev(ev){}

        auto await_ready() noexcept -> bool;

        auto await_suspend(std::coroutine_handle<> await_h) noexcept -> bool;

        auto await_resume() noexcept-> void; 

        context& m_ctx;
        event_base* m_ev;
        std::coroutine_handle<> m_coro_handle{nullptr};
        awaiter_base* next{nullptr};
    };

    event_base(bool initial = false):m_state(initial ? reinterpret_cast<awaiter_base*>(this) : nullptr){}

    ~event_base() noexcept = default;
    event_base(const event_base&)            = delete;
    event_base(event_base&&)                 = delete;
    event_base& operator=(const event_base&) = delete;
    event_base& operator=(event_base&&)      = delete;

    inline auto is_set() const noexcept ->bool {return (void*)m_state.load(std::memory_order_acquire) == (void*)this;}

    auto set_state() noexcept -> void;

    auto resume_all_awaiter(awaiter_base* waiter) noexcept -> void; // 唤醒所有 suspend

    auto register_awaiter(awaiter_base* waiter) noexcept -> bool; // 挂载 suspend awaiter

private:
    std::atomic<awaiter_base*> m_state{nullptr};//链表头指针，指向自己的时候就是set了
};


template<typename return_type = void>
class event : public event_base
{
    // Just make compile success
    // struct awaiter : detail::noop_awaiter
    // {
    //     auto await_resume() -> return_type { return {}; }
    // };
    struct awaiter : public awaiter_base{
        awaiter(context& ctx, event_base* ev):awaiter_base(ctx,ev){}

        auto await_resume()noexcept -> return_type{
            awaiter_base::await_resume();
            return static_cast<event<return_type>*>(m_ev)->val;
        }
    };

public:
    auto wait() noexcept -> awaiter { return awaiter{local_context(),this}; } // return awaitable

    template<typename value_type>
    auto set(value_type&& value) noexcept -> void{
        val = std::forward<return_type>(value);
        set_state();
    }

    return_type val;
};

template<>
class event<> : public event_base
{
public:
    

    auto wait() noexcept -> awaiter_base { return awaiter_base{local_context(),this}; } // return awaitable
    auto set() noexcept -> void {set_state();}
};

/**
 * @brief RAII for event
 *
 */
class event_guard
{
    using guard_type = event<>;

public:
    event_guard(guard_type& ev) noexcept : m_ev(ev) {}
    ~event_guard() noexcept { m_ev.set(); }

private:
    guard_type& m_ev;
};

}; // namespace coro
