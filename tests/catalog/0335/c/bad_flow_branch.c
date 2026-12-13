int branch_choose(int fallback, int override)
{
    const int *chosen = &fallback;
    if (override != 0) {
        int adjusted = override * 2;
        chosen = &adjusted;
    }
    return *chosen;
}
