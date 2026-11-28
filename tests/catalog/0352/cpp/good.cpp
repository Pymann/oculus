#include <string>

namespace example {

std::string label()
{
    std::string text;   // default constructor initialises it
    text += "ok";
    return text;
}

}  // namespace example
