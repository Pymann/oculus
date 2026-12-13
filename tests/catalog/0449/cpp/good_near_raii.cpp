#include <cstddef>
#include <vector>

struct Sample {
    double time;
    double level;
};

std::size_t raii_samples(std::size_t count)
{
    std::vector<Sample> samples(count);
    return samples.size() * sizeof(Sample);
}
