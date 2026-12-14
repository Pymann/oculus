/* OC-0445 on the path engine: a divisor that is zero on a path, and a divisor
   behind a test that leaves zero in. */

int zero_on_branch(int total, int mode)
{
    int parts = 0;
    if (mode == 1) {
        parts = 4;
    }
    return total / parts;
}

int tested_not_negative(int total, int count)
{
    if (count < 0) {
        return -1;
    }
    return total % count;
}

int loop_never_ran(const int *values, int count)
{
    int sum = 0;
    int index;
    for (index = 0; index < count; ++index) {
        sum += values[index];
    }
    return sum / count;
}

int tested_zero_before(int total, int count)
{
    int note = 0;
    if (count == 0) {
        note = 1;
    }
    return total / count + note;
}

/* clean from here on */

int set_on_every_path(int total, int mode)
{
    int parts = 0;
    if (mode == 1) {
        parts = 4;
    } else {
        parts = 2;
    }
    return total / parts;
}

int tested_positive(int total, int count)
{
    if (count <= 0) {
        return -1;
    }
    return total / count;
}

int same_condition(int total, int mode)
{
    int parts = 0;
    if (mode > 2) {
        parts = mode;
    }
    if (mode > 2) {
        total = total / parts;
    }
    return total;
}

int guarded_loop(const int *values, int count)
{
    int sum = 0;
    int index;
    if (count < 1) {
        return 0;
    }
    for (index = 0; index < count; ++index) {
        sum += values[index];
    }
    return sum / count;
}
