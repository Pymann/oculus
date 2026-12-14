int two_count_mismatch(const int *left, const int *right, int count)
{
    int mismatches = 0;
    for (int front = 0, back = count - 1; front < count; front++, back--) {
        if (left[front] == right[back]) {
            continue;
        }
        mismatches++;
    }
    return mismatches;
}
