#include <string>
#include <utility>
#include <vector>

std::size_t branch_store(std::vector<std::string> &archive, std::string entry, bool keep)
{
    if (keep) {
        archive.push_back(std::move(entry));
    }
    return entry.length();
}
