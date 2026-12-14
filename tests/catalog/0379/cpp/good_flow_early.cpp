#include <string>
#include <utility>
#include <vector>

bool early_store(std::vector<std::string> &archive, std::string entry)
{
    if (entry.empty()) {
        return false;
    }
    archive.push_back(std::move(entry));
    return true;
}
