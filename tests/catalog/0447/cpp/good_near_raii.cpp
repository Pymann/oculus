#include <memory>

struct Frame {
    int number;
};

int raii_next(std::unique_ptr<Frame> frame)
{
    const int number = frame->number;
    frame.reset(new Frame{number + 1});
    return frame->number;
}
