#include <cstdio>

int preproc_step(int input)
{
    int level = input * 2;
#ifdef VERBOSE_STEPS
    std::printf("%d\n", level);
#endif
    return input + 1;
}
