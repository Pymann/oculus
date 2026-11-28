#define IN_RANGE(value) (((value) >= 0) && ((value) <= 100))

static int classify(int value)
{
    int result = -1;
    if (IN_RANGE(value)) {   /* the macro is not expanded: counts as 1 */
        result = (value > 50) ? 1 : 0;
    }
    return result;
}
