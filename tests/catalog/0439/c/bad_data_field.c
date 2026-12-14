struct timing {
    double timeout_ms;
    double interval_ms;
};

int field_timeout(void)
{
    const struct timing setting = { 5e9, 10.0 };
    return (int)setting.timeout_ms;
}
