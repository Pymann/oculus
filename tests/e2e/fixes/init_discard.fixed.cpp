// OC-0352 and OC-0126 fixes in C++ (tests/run_tests.sh), both opt-in.
#include <string>
struct Point { int x; int y; };
int next_value();
struct Box { int size() const; };
int sum(const Box &box)
{
    int count = 0;
    float ratio = 0.0F;
    bool done = false;
    const char *name = nullptr;
    Point spot;
    int table[3]{};
    std::string text;
    static_cast<void>(next_value());
    static_cast<void>(box.size());
    count = 1; ratio = 0.5F; done = true; name = "n"; spot.x = 2; table[0] = 3;
    return count + static_cast<int>(ratio) + (done ? 1 : 0) + (name != nullptr ? 1 : 0) + spot.x + table[0] + static_cast<int>(text.size());
}
