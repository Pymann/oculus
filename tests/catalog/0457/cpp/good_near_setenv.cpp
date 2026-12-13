#include <cstdlib>
#include <string>

int setenv_port(int port)
{
    const std::string value = std::to_string(port);
    return setenv("PORT", value.c_str(), 1);
}
