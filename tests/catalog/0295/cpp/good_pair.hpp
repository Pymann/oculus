#ifndef GOOD_PAIR_HPP
#define GOOD_PAIR_HPP
template <typename T>
T larger(T first, T second)
{
    return first < second ? second : first;
}
#endif
