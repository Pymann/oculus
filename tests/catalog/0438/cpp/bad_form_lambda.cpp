#include <cmath>
#include <vector>

double lambda_log_total(const std::vector<double> &values)
{
    double total = 0.0;
    auto add = [&total](double value) { total += std::log(value); };
    for (double value : values) {
        add(value);
    }
    return total;
}
