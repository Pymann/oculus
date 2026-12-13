#include <random>

template <typename Engine>
double sample_unit()
{
    Engine engine(7U);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    return unit(engine);
}

double tmpl_sample()
{
    return sample_unit<std::minstd_rand>();
}
