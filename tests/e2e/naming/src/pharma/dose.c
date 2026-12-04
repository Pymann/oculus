#include "dose.h"

static int ph_scale(int value) { return value * 2; }
static int scale(int value) { return value * 3; }

int PH_Counter = 0;
int counter = 0;

int PH_DoseFor(int weight)
{
    int Result = ph_scale(weight) + scale(weight);
    return Result > PH_MAX_DOSE ? PH_MAX_DOSE : Result;
}

int dose_for_child(int weight)
{
    return weight;
}

int main(void)
{
    return PH_DoseFor(3) + dose_for_child(1) + PH_Counter + counter;
}
