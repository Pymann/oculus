namespace example {

constexpr unsigned long long operator""_km(unsigned long long value)
{
    return value * 1000ULL;
}

constexpr unsigned long long distance = 10_km;

}  // namespace example
