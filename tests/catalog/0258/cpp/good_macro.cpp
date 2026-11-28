#define TRACE(text)

namespace example {

int compute(int value)
{
    TRACE("compute");
    return value * 2;
}

}  // namespace example
