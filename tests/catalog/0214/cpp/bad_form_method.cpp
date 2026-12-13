#include <cerrno>
#include <cstdlib>
#include <string>

class Settings {
public:
    bool read_limit(const std::string &text)
    {
        limit_ = std::strtoul(text.c_str(), nullptr, 10);
        return errno == 0;
    }

private:
    unsigned long limit_ = 0UL;
};

bool method_use(const std::string &text)
{
    Settings settings;
    return settings.read_limit(text);
}
