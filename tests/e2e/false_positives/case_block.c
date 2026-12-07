int pick(int kind, int value)
{
    switch (kind) {
    case 0:
    {
        return value;
    };
    case 1:
    {
        value += 1;
    };
    case 2:
        value *= 2;
        break;
    default:
        break;
    }
    return value;
}
