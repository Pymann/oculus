enum class Speed { slow = 0, fast = 1 };

Speed branch_good_speed(bool turbo)
{
    int raw = 0;
    if (turbo) {
        raw = 1;
    }
    return static_cast<Speed>(raw);
}
