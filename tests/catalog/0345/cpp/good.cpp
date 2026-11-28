#include <string>
#include <vector>

namespace example {

std::vector<std::string> split(const std::string &text);
std::string load(const char *name);

int count_words()
{
    const std::string text = load("input.txt");
    int words = 0;
    for (const std::string &word : split(text)) {
        words += word.empty() ? 0 : 1;
    }
    return words;
}

}  // namespace example
