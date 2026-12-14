#include <functional>

bool good_earlier()
{
    int first = 1;
    int second = 2;
    return std::less<const int *>()(&first, &second);   /* total order */
}
