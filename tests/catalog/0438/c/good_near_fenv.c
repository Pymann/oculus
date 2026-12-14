#include <fenv.h>
#include <math.h>

int fenv_root(double value, double *result)
{
    (void)feclearexcept(FE_ALL_EXCEPT);
    *result = sqrt(value);
    return (fetestexcept(FE_INVALID) != 0) ? -1 : 0;
}
