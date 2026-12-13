#include <memory>
#include <utility>

bool shared_pass_on(std::shared_ptr<int> &target, std::shared_ptr<int> source)
{
    target = std::move(source);
    return source == nullptr;
}
