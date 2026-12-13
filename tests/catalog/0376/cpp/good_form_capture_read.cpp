#include <algorithm>
#include <string>
#include <vector>

void capture_read_sort(std::vector<std::string> &names, const std::string &prefix)
{
    std::sort(names.begin(), names.end(),
              [&prefix](const std::string &left, const std::string &right) {
                  bool left_match = left.compare(0, prefix.size(), prefix) == 0;
                  bool right_match = right.compare(0, prefix.size(), prefix) == 0;
                  if (left_match != right_match) {
                      return left_match;
                  }
                  return left < right;
              });
}
