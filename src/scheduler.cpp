#include "coro/scheduler.hpp"

namespace coro
{
auto scheduler::init_impl(size_t ctx_cnt) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    detail::init_meta_info();
    m_ctx_cnt = ctx_cnt;
    m_ctxs    = detail::ctx_container{};    //std::vector<std::unique_ptr<context>>;
    m_ctxs.reserve(m_ctx_cnt);  //context数量
    for (int i = 0; i < m_ctx_cnt; i++)
    {
        m_ctxs.emplace_back(std::make_unique<context>());
    }
    m_dispatcher.init(m_ctx_cnt, &m_ctxs);//就是维护了一个分发序号而已

    //维护引用计数
    m_ctx_stop_flag = stop_flag_type(m_ctx_cnt, atomic_ref_wrapper<int>{.val = 1});
    m_stop_token = m_ctx_cnt;

#ifdef ENABLE_MEMORY_ALLOC
    coro::allocator::memory::mem_alloc_config config;
    m_mem_alloc.init(config);
    ginfo.mem_alloc = &m_mem_alloc;
#endif
}

auto scheduler::loop_impl() noexcept -> void
{
    // TODO[lab2b]: Add you codes
    for(int i = 0; i < m_ctx_cnt; i++){
        m_ctxs[i]->set_stop_cb(
            [this,i](){
                //调用回调减去scheduler中的引用计数
                auto cnt = std::atomic_ref(this->m_ctx_stop_flag[i].val).fetch_and(0,std::memory_order_acq_rel);

                //引用计数减到0，自动的调用scheduler停止方法
                if(this->m_stop_token.fetch_sub(cnt) == cnt)
                    this->stop_impl();
            }
        );
        
        m_ctxs[i]->start();
    }

    // 2. [新增] 阻塞等待所有 context 线程退出
    for(int i = 0; i < m_ctx_cnt; i++){
        m_ctxs[i]->join();
    }
}

auto scheduler::stop_impl() noexcept -> void
{
    // TODO[lab2b]: example function
    // This is an example which just notify stop signal to each context,
    // if you don't need this, function just ignore or delete it
    for (int i = 0; i < m_ctx_cnt; i++)//停止方法调用，停止contex中的工作线程
    {
        m_ctxs[i]->notify_stop();
    }
}

auto scheduler::submit_task_impl(std::coroutine_handle<> handle) noexcept -> void
{
    // TODO[lab2b]: Add you codes
    size_t ctx_id = m_dispatcher.dispatch();
    //contex 的引用计数标志需要保持0/1-fetch or
    //总的引用计数需要保持为活跃的contex计数-fetch add
    m_stop_token.fetch_add(
        1 - std::atomic_ref(m_ctx_stop_flag[ctx_id].val).fetch_or(1,std::memory_order_acq_rel),
        std::memory_order_acq_rel);
    m_ctxs[ctx_id]->submit_task(handle);
}
}; // namespace coro
