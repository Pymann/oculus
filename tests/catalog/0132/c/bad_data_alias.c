int alias_inside(void)
{
    double readings[4] = { 0.0 };
    double backup[4] = { 0.0 };
    double *probe = backup;
    double *limit = readings + 4;
    return probe < limit;
}
