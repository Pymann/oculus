enum class Mode { off = 0, on = 1 };

template <int Code>
Mode tmpl_mode()
{
    return static_cast<Mode>(Code);
}

Mode tmpl_pick()
{
    return tmpl_mode<9>();
}
