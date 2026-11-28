#include <cstdio>
#include <string>

namespace example {

void show(const std::string &text)
{
    std::printf("%s\n", text.c_str());
}

}  // namespace example
