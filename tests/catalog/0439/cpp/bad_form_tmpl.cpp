template <typename Target>
Target convert(double value)
{
    return static_cast<Target>(value);
}

int tmpl_samples()
{
    return convert<int>(1e30);
}
