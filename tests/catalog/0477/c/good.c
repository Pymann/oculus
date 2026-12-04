#define PH_MAX_DOSE 100

static int scale(int value)
{
    return value * 2;
}

int PH_DoseFor(int weight)
{
    int result = scale(weight);
    return result > PH_MAX_DOSE ? PH_MAX_DOSE : result;
}

int main(void)
{
    return PH_DoseFor(3);
}
