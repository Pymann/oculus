void xfile_mark_done(char *status);

void xfile_finish(void)
{
    xfile_mark_done("pending");
}
