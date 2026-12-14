/* OC-0091 on the path engine: a shift amount that is out of range on a path, and
   one behind a test that allows the width. */

unsigned width_on_branch(unsigned value, int wide)
{
    unsigned amount;
    if (wide != 0) {
        amount = 32U;
    } else {
        amount = 4U;
    }
    return value << amount;
}

unsigned test_too_wide(unsigned position)
{
    if (position > 40U) {
        return 0U;
    }
    return 1U << position;
}

unsigned loop_one_too_far(void)
{
    unsigned mask = 0U;
    unsigned index;
    for (index = 0U; index <= 32U; index++) {
        mask |= 1U << index;
    }
    return mask;
}

/* clean from here on */

unsigned long long wide_operand(unsigned position)
{
    if (position > 40U) {
        return 0U;
    }
    return 1ULL << position;
}

unsigned test_fits(unsigned position)
{
    if (position >= 32U) {
        return 0U;
    }
    return 1U << position;
}

unsigned loop_fits(unsigned count)
{
    unsigned mask = 0U;
    unsigned index;
    for (index = 0U; (index < count) && (index < 32U); index++) {
        mask |= 1U << index;
    }
    return mask;
}
