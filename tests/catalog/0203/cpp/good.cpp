#include <cstring>
#include <string>

std::string good_name(const char *source)
{
    std::string name(source);   /* grows as needed */
    name += "_copy";
    return name;
}
