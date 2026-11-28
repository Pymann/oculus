#define MEMBER(name) int m_##name

namespace example {

struct Point {
    MEMBER(x);
};

}  // namespace example
