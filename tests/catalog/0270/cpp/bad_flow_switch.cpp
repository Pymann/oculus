const double &switch_pick(int which, const double &low, const double &mid, const double &high)
{
    switch (which) {
    case 0:
        return low;
    case 1:
        return mid;
    default:
        return high;
    }
}
