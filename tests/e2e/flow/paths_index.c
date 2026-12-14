/* OC-0130 on the path engine: an index outside an array of known size on a
   path, or behind a test that lets the size through.  Addresses one past the
   end, tests that keep the index inside and an index known only from a
   comparison with another variable are fine. */
int branch_index(int wide)
{
    int values[4] = { 1, 2, 3, 4 };
    int index = 0;
    if (wide != 0) {
        index = 5;
    }
    return values[index];
}

int loop_past(void)
{
    int values[8] = { 0 };
    int total = 0;
    for (int index = 0; index <= 8; index++) {
        total += values[index];
    }
    return total;
}

int negative(int flag)
{
    int values[4] = { 1, 2, 3, 4 };
    int index = 2;
    if (flag < 0) {
        index = -1;
    }
    return values[index];
}

int *one_past(void)
{
    static int values[4];
    int index = 4;
    return &values[index];
}

int guarded(unsigned int index)
{
    static const int values[4] = { 1, 2, 3, 4 };
    if (index < 4U) {
        return values[index];
    }
    return 0;
}

int compared(int wanted, int count)
{
    int values[4] = { 1, 2, 3, 4 };
    int found = -1;
    for (int index = 0; index < 4 && index < count; index++) {
        if (index == wanted) {
            found = values[index];
        }
    }
    return found;
}

int two_sided(int index)
{
    int values[4] = { 1, 2, 3, 4 };
    if ((index < 0) || (index > 4)) {
        return 0;
    }
    return values[index];
}

int two_sided_ok(int index)
{
    int values[4] = { 1, 2, 3, 4 };
    if ((index < 0) || (index > 3)) {
        return 0;
    }
    return values[index];
}
