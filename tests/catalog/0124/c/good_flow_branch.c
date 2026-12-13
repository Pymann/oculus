int sum8(const int values[8]);

int branch_sum(int use_first)
{
    int first[8] = { 0 };
    int second[16] = { 0 };
    const int *source = (use_first != 0) ? first : second;
    return sum8(source);
}
