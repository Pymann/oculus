#ifndef GOOD_LIMITS_HPP
#define GOOD_LIMITS_HPP
constexpr int max_retries = 3;
inline int twice(int value) { return value * 2; }
template <typename T> T half(T value) { return value / 2; }
#endif
