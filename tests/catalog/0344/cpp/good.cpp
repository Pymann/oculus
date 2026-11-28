#include <mutex>

namespace example {

int compute();

class Table {
public:
    void touch()
    {
        std::lock_guard<std::mutex> guard(lock_);
        static_cast<void>(compute());
    }
private:
    std::mutex lock_;
};

}  // namespace example
