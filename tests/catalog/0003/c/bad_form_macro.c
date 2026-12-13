#define FORCE_INT(object, value) (*(int *)&(object) = (value))

static const int macro_version = 3;

void macro_bump_version(void)
{
    FORCE_INT(macro_version, 4);
}
