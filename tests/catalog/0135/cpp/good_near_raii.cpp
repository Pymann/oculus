#include <memory>
#include <string>

std::unique_ptr<std::string> raii_greeting(const std::string &name)
{
    std::string text = "hello " + name;
    return std::make_unique<std::string>(text);   // a copy on the heap, owned by the caller
}

std::string raii_copy(const std::string &name)
{
    std::string text = name + "!";
    return text;
}
