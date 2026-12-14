void pick_scale(int unit)
{
    int factor = 1;
    switch (unit) {
    case 1:
        factor = 1000;
        break;
    case 2:
        factor = 1000000;
        break;
    default:
        break;
    }
}
