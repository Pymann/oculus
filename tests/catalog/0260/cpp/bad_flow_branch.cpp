int branch_fee(int amount, bool member)
{
    int base = amount / 10;
    if (member) {
        return base / 2;
    }
    return base;
}
