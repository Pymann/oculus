#include <string>

std::string &ref_greeting(const std::string &name)
{
    std::string text = "hello " + name;
    std::string &alias = text;
    return alias;
}
