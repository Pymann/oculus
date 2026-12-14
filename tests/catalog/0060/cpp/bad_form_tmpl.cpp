template <typename T>
T tmpl_pick(bool first, T fallback)
{
    T chosen;
    if (first) {
        chosen = fallback;
    }
    return chosen;
}

int tmpl_use(bool first)
{
    return tmpl_pick<int>(first, 3);
}
