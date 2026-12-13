int param_scaled(int factor)
{
    const int *view = &factor;
    return view[1] * factor;
}
