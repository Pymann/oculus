[[unsequenced]] int redecl_square(int value);

int redecl_square(int value)
{
    return value * value;
}

[[unsequenced]] int redecl_quad(int value)
{
    return redecl_square(redecl_square(value));
}
