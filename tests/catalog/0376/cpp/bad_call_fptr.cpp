#include <algorithm>
#include <vector>

static int fptr_calls = 0;

static bool by_size(int left, int right)
{
    fptr_calls++;
    return left < right;
}

void fptr_sort(std::vector<int> &items)
{
    std::stable_sort(items.begin(), items.end(), by_size);
}
