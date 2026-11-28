int list_directory(const char *path);

static int list_files(void)
{
    return list_directory(".");
}
