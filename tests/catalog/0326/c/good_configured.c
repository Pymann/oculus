int compute(int input);

#define TRACE(value)

int configured(int input)
{
    int result = compute(input);
    TRACE(result);              /* used in another configuration */
    int status = compute(result);
#ifdef WITH_STATUS
    return status;
#endif
    return input;
}
