#include <type_traits>

template <typename T, typename = typename std::enable_if<std::is_integral<T>::value>::type>
int size_of(T) { return 1; }

int size_of(double) { return 2; }

template <typename T>
int twice(T, T) { return 1; }

int twice(int) { return 2; }

int use() { return size_of(1.5) + twice(3); }
