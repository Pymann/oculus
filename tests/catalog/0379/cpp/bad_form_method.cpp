#include <string>
#include <utility>

class Mailbox {
public:
    std::string take()
    {
        std::string result = std::move(pending_);
        if (pending_.size() > 0U) {
            result += "+";
        }
        return result;
    }

private:
    std::string pending_ = "hello";
};

std::string method_take()
{
    Mailbox box;
    return box.take();
}
