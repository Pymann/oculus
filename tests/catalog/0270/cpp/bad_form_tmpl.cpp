template <typename T>
const T &tmpl_smaller(const T &left, const T &right)
{
    return (right < left) ? right : left;
}

int tmpl_use(int first, int second)
{
    return tmpl_smaller(first, second);
}
