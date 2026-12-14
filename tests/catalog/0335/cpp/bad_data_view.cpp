#include <string>
#include <string_view>

char view_first(const std::string &name)
{
    std::string_view label = name + ".txt";
    return label[0];
}
