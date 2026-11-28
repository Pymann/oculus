#include <vector>

int main()
{
    int result = 1;
    try {
        const std::vector<int> values(1000U);
        result = static_cast<int>(values.size() % 2U);
    } catch (...) {
        result = 1;
    }
    return result;
}
