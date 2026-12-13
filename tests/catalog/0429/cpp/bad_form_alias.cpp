#include <cstdarg>
#include <cstdint>

using Channel = std::uint8_t;

Channel alias_first_channel(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    Channel channel = va_arg(args, Channel);
    va_end(args);
    return channel;
}
