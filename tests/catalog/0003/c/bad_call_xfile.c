void xfile_overwrite(const int *target, int value);
int *xfile_writable(const int *target);

static const int xfile_threshold = 12;
static const int xfile_ceiling = 40;

void xfile_lower_threshold(void)
{
    xfile_overwrite(&xfile_threshold, 6);
    *xfile_writable(&xfile_ceiling) = 30;
}
