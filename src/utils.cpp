#include <cassert>
#include <fcntl.h>

#include "coro/utils.hpp"

namespace coro::utils
{
auto set_fd_noblock(int fd) noexcept -> void
{
    int flags = fcntl(fd, F_GETFL, 0);// 获取文件描述符的当前标志
    assert(flags >= 0);

    flags |= O_NONBLOCK;// 添加非阻塞标志
    assert(fcntl(fd, F_SETFL, flags) >= 0);// 设置新的标志
}

auto get_null_fd() noexcept -> int
{
    auto fd = open("/dev/null", O_RDWR);
    return fd;
}

auto trim(std::string& s, const char* to_trim) noexcept -> std::string&
{
    if (s.empty())
    {
        return s;
    }

    s.erase(0, s.find_first_not_of(to_trim));
    s.erase(s.find_last_not_of(to_trim) + 1);
    return s;
}
}; // namespace coro::utils