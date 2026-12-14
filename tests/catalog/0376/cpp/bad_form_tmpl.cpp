#include <algorithm>
#include <vector>

template <typename T>
struct TallyGreater {
    int *tally;

    bool operator()(const T &left, const T &right) const
    {
        ++*tally;
        return left > right;
    }
};

int tmpl_sort_descending(std::vector<double> &items)
{
    int tally = 0;
    TallyGreater<double> greater = { &tally };
    std::sort(items.begin(), items.end(), greater);
    return tally;
}
