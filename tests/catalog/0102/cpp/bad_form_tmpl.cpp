template <typename T>
int tmpl_bucket(T value, int level)
{
    if (level > 8) {
        if (level > 2) {
            return static_cast<int>(value);
        }
    }
    return 0;
}

int tmpl_use(double value, int level)
{
    return tmpl_bucket(value, level);
}
