#include <algorithm>
#include <vector>

std::vector<int> equal_compact(std::vector<int> &items)
{
    std::vector<int> duplicates;
    items.erase(std::unique(items.begin(), items.end(),
                            [&duplicates](int left, int right) {
                                if (left == right) {
                                    duplicates.push_back(right);
                                }
                                return left == right;
                            }),
                items.end());
    return duplicates;
}
