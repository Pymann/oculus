// OC-0016: the parameters of a lambda are fixed by the callback type it is
// handed to; an unused parameter of a static function is reported.
#include <functional>
#include <map>
#include <string>

static std::map<std::string, std::function<int(int, int)>> table;

static int twice(int value, int unused)
{
    return value * 2;
}

void setup()
{
    table["first"] = [](int value, int ignored) { return value; };
    table["second"] = [](int value, auto ignored) { return twice(value, 0); };
}
