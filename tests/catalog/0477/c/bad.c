#define MAX_DOSE 100

int dose_for(int weight)
{
    int Result = weight * 2;
    return Result > MAX_DOSE ? MAX_DOSE : Result;
}
