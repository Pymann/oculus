enum class Unit { meter = 0, foot = 1 };

static int imperial_code()
{
    return 1;
}

Unit helper_good_unit()
{
    return static_cast<Unit>(imperial_code());
}
