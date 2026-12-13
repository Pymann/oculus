#include <ctime>

class Clock {
public:
    const char *now_text() const
    {
        const std::time_t now = std::time(nullptr);
        const std::tm *moment = std::localtime(&now);
        return (moment != nullptr) ? std::asctime(moment) : "";
    }
};

static const char *show_now()
{
    const Clock clock;
    return clock.now_text();
}
