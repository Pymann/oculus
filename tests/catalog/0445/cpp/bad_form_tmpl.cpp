template <typename T>
T tmpl_share(T total, T parts)
{
    return total / parts;
}

int tmpl_share_int(int total, int parts)
{
    return tmpl_share(total, parts);
}
