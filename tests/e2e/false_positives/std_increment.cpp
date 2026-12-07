// OC-0096: a call of the standard library is judged by what it changes.
#include <string>
#include <vector>

std::string label(int count)
{
    // std::to_string takes its argument by value: count is the only object changed
    std::string name = "dispatch_" + std::to_string(count++);
    return name;
}

void collect(std::vector<int> &out, const int *values, int idx)
{
    // push_back changes out as well: reported
    out.push_back(values[idx++]);
}
