extern char region_start[];
extern char region_end[];

unsigned long region_size(void)
{
    return (unsigned long)(region_end - region_start);   /* bounds set by the linker */
}
