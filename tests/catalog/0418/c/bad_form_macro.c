#define PURE_FN [[unsequenced]]

int macro_bias = 3;

PURE_FN int macro_biased(int value)
{
    return value + macro_bias;
}
