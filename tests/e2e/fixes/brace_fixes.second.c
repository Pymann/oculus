/* Brace fixes of `oculus --fix` (OC-0109, tests/run_tests.sh). */
int count_positive(const int *values, int size)
{
    int total = 0;
    for (int idx = 0; idx < size; ++idx) {
        if (values[idx] > 0) {
            ++total;
        }
    }
    if (total > 100) { total = 100; }
    else { total = total + 0; }
    while (total > 1000) {
        total = total - 1;
    }
    return total;
}
