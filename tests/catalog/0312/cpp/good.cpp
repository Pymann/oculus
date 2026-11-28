#include <stdexcept>

namespace example {

// Closing may throw.
void close_handle(int handle);
void close_handle(int handle) { if (handle < 0) { throw std::runtime_error("bad"); } }

// The destructor catches everything that closing may throw.
class File {
public:
    File() = default;
    File(const File &) = delete;
    File(File &&) = delete;
    File &operator=(const File &) = delete;
    File &operator=(File &&) = delete;
    ~File()
    {
        try {
            close_handle(handle_);
        } catch (...) {
        }
    }
private:
    int handle_ = 0;
};

}  // namespace example
