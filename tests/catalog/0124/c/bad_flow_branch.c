int sum8(const int values[8]);

int branch_total(int use_full)
{
    int full[8] = { 0 };
    int part[5] = { 0 };
    const int *source;
    if (use_full != 0) {
        source = full;
    } else {
        source = part;
    }
    return sum8(source);
}
