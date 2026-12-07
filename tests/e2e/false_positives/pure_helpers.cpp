// OC-0098: helpers that change only their own copies have no persistent side
// effect, also when they write the copy through a reference or operator[]
// (seen in AIML: `!filter.empty() && !icontains(cls, filter)`).
#include <cctype>
#include <cstddef>
#include <string>

static bool icontains(const std::string &hay, const std::string &needle) {
    std::string low = hay;
    std::string part = needle;
    for (char &chr : low) {
        chr = static_cast<char>(std::tolower(static_cast<unsigned char>(chr)));
    }
    for (std::size_t idx = 0; idx < part.size(); ++idx) {
        part[idx] = static_cast<char>(std::tolower(static_cast<unsigned char>(part[idx])));
    }
    return low.find(part) != std::string::npos;
}

bool matches(const std::string &filter, const std::string &name) {
    return filter.empty() || icontains(name, filter);
}
