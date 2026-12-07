// OC-0260: the hidden variables of a range-based for (__range, __begin,
// __end) are no variables of the code; a by-value loop variable is left out
// by the rule.  Only `limit`, never modified, is reported.
#include <cstddef>
#include <vector>

int count_words(const std::vector<std::size_t> &sizes) {
    int total = 0;
    int limit = 3;
    for (const char *word : {"ref<", "ptr<"}) {
        total += word[0] == 'r' ? 1 : 0;
    }
    for (std::size_t size : sizes) {
        total += static_cast<int>(size);
    }
    return total + limit;
}
