#include <cstdlib>
#include <string>

class Options {
public:
    void set_retries(const std::string &text)
    {
        retries_ = std::strtol(text.c_str(), nullptr, 10);
    }

private:
    long retries_ = 0;
};

void method_retries(Options &options)
{
    options.set_retries("3");
}
