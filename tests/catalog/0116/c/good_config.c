static int clock_kind(int clock_id)
{
    int result = -1;
    switch (clock_id) {
#if defined(CLOCK_KIND_REALTIME)
    case 1:
        result = 10;
        break;
#endif
    default:
        result = -1;
        break;
    }
    return result;
}
