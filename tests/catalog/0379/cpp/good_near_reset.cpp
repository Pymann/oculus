#include <memory>
#include <string>
#include <utility>
#include <vector>

std::size_t reset_reuse(std::vector<std::string> &archive, std::string entry,
                        std::unique_ptr<int> &slot, std::unique_ptr<int> value)
{
    archive.push_back(std::move(entry));
    entry.assign("next");
    slot = std::move(value);
    value.reset(new int(1));
    return entry.size() + static_cast<std::size_t>(*value);
}
