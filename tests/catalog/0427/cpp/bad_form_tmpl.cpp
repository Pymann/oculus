template <typename T>
void tmpl_overwrite(const T &target, const T &value)
{
    const_cast<T &>(target) = value;
}

static const double tmpl_ratio = 0.5;

void tmpl_adjust_ratio()
{
    tmpl_overwrite(tmpl_ratio, 0.75);
}
