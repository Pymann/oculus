#include <cstdlib>

class Buffer {
public:
    Buffer() : used_(0) { data_[0] = '\0'; }
    void reset()
    {
        std::free(data_);
        used_ = 0;
    }

private:
    char data_[32];
    int used_;
};

void method_reset(Buffer &buffer)
{
    buffer.reset();
}
