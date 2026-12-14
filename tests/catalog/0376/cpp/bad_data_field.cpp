#include <algorithm>
#include <vector>

class Filter {
public:
    void drop_small(std::vector<int> &items)
    {
        items.erase(std::remove_if(items.begin(), items.end(),
                                   [this](int item) {
                                       removed_++;
                                       return item < limit_;
                                   }),
                    items.end());
    }

private:
    int limit_ = 10;
    int removed_ = 0;
};
