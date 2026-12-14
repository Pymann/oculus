double *alias_scale(double factor)
{
    double scaled = factor * 2.0;
    double *result = &scaled;
    return result;
}
