static const double *global_current;

double global_scaled(double input)
{
    {
        double scaled = input * 1.5;
        global_current = &scaled;
    }
    return *global_current;
}
