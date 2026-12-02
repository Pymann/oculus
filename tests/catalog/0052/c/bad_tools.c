#include "bad_tools.h"

int tool_limit(void)
{
    return 8;
}

int tool_count(void)
{
    return tool_limit() / 2;
}
