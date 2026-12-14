static const int corr_default = 8;
static int corr_custom = 8;

static void corr_update(int use_default, int value)
{
    const int *source = use_default ? &corr_default : &corr_custom;
    if (!use_default) {
        *(int *)source = value;   /* only reached when source points to corr_custom */
    }
}
