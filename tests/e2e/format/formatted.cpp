// Input of `oculus format` (tests/run_tests.sh): formatted.cpp is the result.
#include <vector>
namespace demo {
struct Point {
    int x;
    int y;
};
class Counter {
public:
    int count(const std::vector<int> &values) const {
        int total = 0;
        for (int idx = 0; idx<(int)values.size(); ++idx)
            if (values[idx]>0)
                ++total;
            else
                --total;
        switch (total) {
            case 0:
                return 0;
            default:
                break;
        }
        return total;
    }
private:
    int last_ = 0;
};
}

int main()
{
    demo::Counter counter;
    std::vector<int> values{1, 2,
        3};
    int sum = counter.count(values) +
        1;
    return sum == 0 ? 1:0;
}
