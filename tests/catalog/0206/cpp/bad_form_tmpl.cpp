#include <cstdio>
#include <ctime>

template <typename Out>
void stamp(Out out, std::time_t when)
{
    const std::tm *local = std::localtime(&when);
    const std::tm *utc = std::gmtime(&when);
    if ((local != nullptr) && (utc != nullptr)) {
        out(local->tm_hour, utc->tm_hour);
    }
}

static void print_hours(int local, int utc)
{
    std::printf("%d %d\n", local, utc);
}

void tmpl_stamp(std::time_t when)
{
    stamp(print_hours, when);
}
