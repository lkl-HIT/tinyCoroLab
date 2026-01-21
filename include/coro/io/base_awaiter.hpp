#pragma once

#include <coroutine>

#include "coro/context.hpp"
#include "coro/io/io_info.hpp"
#include "coro/uring_proxy.hpp"

namespace coro::io::detail
{

class base_io_awaiter
{
public:
    base_io_awaiter() noexcept : m_urs(coro::detail::local_engine().get_free_urs())//获取sqe
    {
        // TODO: you should no-block wait when get_free_urs return nullptr,
        // this means io submit rate is too high.
        assert(m_urs != nullptr && "io submit rate is too high");
    }

    constexpr auto await_ready() noexcept -> bool { return false; }

    auto await_suspend(std::coroutine_handle<> handle) noexcept -> void { m_info.handle = handle; }

    auto await_resume() noexcept -> int32_t { return m_info.result; }

protected:
    io_info             m_info;//自定义结构体，设置好上层协程的句柄和一些上下文信息
    coro::uring::ursptr m_urs;//获得一个sqe
};

}; // namespace coro::io::detail