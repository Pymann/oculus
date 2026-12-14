int switch_mode;

[[unsequenced]] int switch_round(int value, int kind)
{
    switch (kind) {
    case 0:
        return value;
    case 1:
        return value + switch_mode;
    default:
        return 0;
    }
}
