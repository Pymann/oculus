int last_total;

void store_total(int left, int right)
{
    int sum = left + right;
    last_total = sum * 2;
}
