#include <string>

using TextRef = const std::string &;

TextRef alias_echo(TextRef text)
{
    return text;
}
