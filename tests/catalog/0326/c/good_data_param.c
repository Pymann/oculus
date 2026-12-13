void param_result(int *result, int input)
{
    *result = input * 2;   /* writes the caller's object, not a local */
}
