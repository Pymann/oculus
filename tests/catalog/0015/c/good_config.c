static int checked_read(const int *item)
{
    int result = -1;
#ifdef CHECK_NULL
    if (item == 0) {
        goto fail;
    }
#endif
    result = *item;
fail:
    return result;
}
