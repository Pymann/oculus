template <typename Target>
Target convert(double value)
{
    return static_cast<Target>(value);
}

long long tmpl_ticks()
{
    return convert<long long>(1e15) + convert<int>(1e9);
}
