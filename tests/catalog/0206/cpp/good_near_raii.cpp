#include <cstring>
#include <string>
#include <vector>

std::vector<std::string> raii_texts(int last)
{
    std::vector<std::string> texts;
    for (int code = 1; code <= last; ++code) {
        texts.emplace_back(std::strerror(code));
    }
    return texts;
}
