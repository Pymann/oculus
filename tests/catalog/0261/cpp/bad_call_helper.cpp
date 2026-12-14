enum class Unit { meter = 0, foot = 1 };

static int default_unit_code()
{
    return 6;
}

Unit helper_unit()
{
    return static_cast<Unit>(default_unit_code());
}
