/* Divisors and shift amounts that are the result of a helper function. */

static int count_marks(const char *text) {
    int count = 0;
    while (*text != '\0') {
        if (*text == '!') {
            count++;
        }
        text++;
    }
    return count;
}

static unsigned full_width(void) {
    return 32U;
}

static int fixed_step(void) {
    return 4;
}

/* the helper returns zero when the loop finds nothing */
int per_mark(int total, const char *text) {
    return total / count_marks(text);
}

/* the helper returns the width of the shifted type */
unsigned top_bit(void) {
    return 1U << full_width();
}

/* through a variable: the helper always returns the same number */
unsigned top_bit_later(void) {
    unsigned amount = full_width();
    return 1U << amount;
}

/* a helper that never returns zero: nothing to report */
int per_step(int total) {
    return total / fixed_step();
}

/* the result is tested first: nothing to report */
int per_mark_checked(int total, const char *text) {
    int marks = count_marks(text);
    if (marks == 0) {
        return 0;
    }
    return total / marks;
}
