#define PORTABLE_INLINE inline __attribute__((always_inline))

PORTABLE_INLINE int twice(int value)
{
    return value * 2;
}
