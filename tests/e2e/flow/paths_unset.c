/* OC-0060 on the path engine: a read that a path reaches on which the variable
   was never set. */

int loop_may_not_run(const int *items, int count)
{
    int last;
    for (int index = 0; index < count; index++) {
        if (items[index] != 0) {
            last = index;
        }
    }
    return last;
}

int set_in_one_case(int kind)
{
    int size;
    int known = 0;
    if (kind == 1) {
        size = 4;
        known = 1;
    }
    if (kind == 2) {
        known = 1;
    }
    if (known != 0) {
        return size;
    }
    return 0;
}

/* clean from here on */

int flag_says_set(const int *items, int count)
{
    int last;
    int found = 0;
    for (int index = 0; index < count; index++) {
        if (items[index] != 0) {
            last = index;
            found = 1;
        }
    }
    if (found != 0) {
        return last;
    }
    return -1;
}

void fill(int *slot);

int set_by_callee(void)
{
    int value;
    fill(&value);
    return value;
}

int same_test_twice(int kind)
{
    int size;
    if (kind > 3) {
        size = kind;
    }
    if (kind > 3) {
        return size;
    }
    return 0;
}
