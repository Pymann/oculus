// OC-0438: a sum of squares of std::vector elements is never negative; a sum
// of products of two different vectors may be (line 17).
#include <cmath>
#include <vector>

float vector_length(const std::vector<float> &values) {
    float sum = 0.0f;
    for (size_t idx = 0; idx < values.size(); idx++) sum += values[idx] * values[idx];
    return std::sqrt(sum);
}

float vector_dot_root(const std::vector<float> &left, const std::vector<float> &right) {
    float sum = 0.0f;
    for (size_t idx = 0; idx < left.size(); idx++) {
        sum += left[idx] * right[idx];
    }
    return sqrtf(sum);
}
