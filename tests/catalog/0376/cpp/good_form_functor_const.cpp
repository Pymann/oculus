#include <algorithm>
#include <vector>

class Above {
public:
    explicit Above(int limit) : limit_(limit) {}

    bool operator()(int item) const
    {
        return item > limit_;
    }

private:
    int limit_;
};

long functor_count_above(const std::vector<int> &items, int limit)
{
    return std::count_if(items.begin(), items.end(), Above(limit));
}
