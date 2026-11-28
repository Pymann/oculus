#include <mutex>

namespace example {

class Table {
public:
    int size()
    {
        std::lock_guard<std::mutex> guard(lock_);   // used for its constructor and destructor
        return size_;
    }

private:
    std::mutex lock_;
    int size_ = 0;
};

}  // namespace example
