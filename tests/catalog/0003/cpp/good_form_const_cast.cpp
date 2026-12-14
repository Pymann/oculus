static int cast_total = 0;

static void add_to(const int &view, int amount)
{
    const_cast<int &>(view) += amount;   // refers to a non-const object
}

int cast_accumulate(int amount)
{
    add_to(cast_total, amount);
    return cast_total;
}
