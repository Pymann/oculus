#include <cstddef>

double array_drain(double *samples, std::size_t count)
{
    delete[] samples;
    return (count > 0) ? samples[count - 1] : 0.0;
}
