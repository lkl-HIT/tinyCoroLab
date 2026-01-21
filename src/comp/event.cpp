#include "coro/comp/event.hpp"
#include "coro/scheduler.hpp"

namespace coro
{
// TODO[lab4a] : Add codes if you need
    auto event_base::awaiter_base::await_ready()noexcept->bool{
        m_ctx.register_wait();
        return m_ev->is_set();
    }

    auto event_base::awaiter_base::await_suspend(std::coroutine_handle<> await_h)noexcept->bool{
        if(m_ev->is_set())return false;
        m_coro_handle = await_h;
        return m_ev->register_awaiter(this);
    }

    auto event_base::awaiter_base::await_resume() noexcept -> void
    {
        m_ctx.unregister_wait();
    }


    auto event_base::register_awaiter(awaiter_base* waiter)noexcept->bool{
        // event_base* state_old = m_state.load(std::memory_order_acquire);
        // const auto state_old = this;
        awaiter_base* old_value = nullptr;
        do
        {
            old_value = m_state.load(std::memory_order_acquire);
            if((void*)old_value == (void*)this){
                waiter->next = nullptr;
                return false;
            }
            waiter->next = old_value;
        } while (!m_state.compare_exchange_weak(old_value,waiter,std::memory_order_acq_rel));//保证不看到旧值，以及当前线程之后对此的原子操作不会重排到这之前
                                                                                            //release-release就是保证当前的修改对acquire可见和不被重排到这之后
        
        return true;                                                                                    
    }

    auto event_base::set_state() noexcept -> void{
        auto flag = m_state.exchange(reinterpret_cast<awaiter_base*>(this),std::memory_order_acq_rel);
        if((void*) flag != (void*)this){
            auto waiter = flag;
            resume_all_awaiter(waiter);
        }
    }


    //设定ctx到awaiter的作用在这体现，提交回原来的队列
    auto event_base::resume_all_awaiter(awaiter_base* waiter) noexcept -> void{
        while (waiter != nullptr)
        {
            waiter->m_ctx.submit_task(waiter->m_coro_handle);
            waiter = waiter->next;
        }
        
    }


    


};