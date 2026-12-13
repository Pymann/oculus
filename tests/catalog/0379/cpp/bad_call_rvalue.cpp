#include <string>
#include <utility>

static std::string rvalue_sink;

static void consume(std::string &&text)
{
    rvalue_sink = std::move(text);
}

bool rvalue_send(std::string text)
{
    consume(std::move(text));
    return text.empty();
}
