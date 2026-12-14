static long tmpl_copies = 0;

template <typename T>
struct Holder {
    Holder() = default;
    Holder(const Holder &other) : value(other.value) { tmpl_copies += 1; }
    T value{};
};

Holder<int> tmpl_duplicate(const Holder<int> &source)
{
    return Holder<int>(source);
}
