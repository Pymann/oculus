int loop_scan(void)
{
    char text[16] = "oculus";
    int count = 0;
    for (const char *cursor = text; (cursor < text + 16) && (*cursor != '\0'); cursor++) {
        count++;
    }
    return count;
}
