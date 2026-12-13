#include <cstdint>
#include <sys/socket.h>
#include <sys/types.h>

template <typename T>
struct Record {
    std::uint8_t tag;
    T value;
};

template <typename T>
ssize_t tmpl_send_record(int sock, std::uint8_t tag, T value)
{
    Record<T> record{};
    record.tag = tag;
    record.value = value;
    return send(sock, &record, sizeof record, 0);
}

template ssize_t tmpl_send_record<std::uint32_t>(int, std::uint8_t, std::uint32_t);
