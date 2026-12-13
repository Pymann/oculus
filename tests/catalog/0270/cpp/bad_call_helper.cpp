static const long &helper_identity(const long &value)
{
    return value;
}

const long &helper_outer(const long &value)
{
    return helper_identity(value);
}
