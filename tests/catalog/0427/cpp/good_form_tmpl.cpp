template <typename T>
static void reset_through_view(const T &view)
{
    const_cast<T &>(view) = T();
}

int tmpl_reset_local()
{
    int value = 7;   // not defined const
    reset_through_view(value);
    return value;
}
