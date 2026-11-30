#ifndef GOOD_CONFIG_HPP
#define GOOD_CONFIG_HPP

#if defined(__linux__)
constexpr int platform = 1;
#else
constexpr int platform = 0;
#endif

#endif
