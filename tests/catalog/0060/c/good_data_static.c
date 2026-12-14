static int total_calls;

int static_count(void)
{
    static int local_calls;
    local_calls++;
    total_calls++;
    return local_calls + total_calls;
}
