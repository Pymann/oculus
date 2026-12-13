#include <unistd.h>

template <typename Value>
struct TmplFrame {
    char kind;
    Value payload;
};

template <typename Value>
ssize_t tmpl_emit(int handle, Value payload)
{
    TmplFrame<Value> frame;
    frame.kind = 'f';
    frame.payload = payload;
    return write(handle, &frame, sizeof frame);
}

ssize_t tmpl_emit_double(int handle, double payload)
{
    return tmpl_emit(handle, payload);
}
