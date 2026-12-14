static void read_into(int &target)
{
    target = 7;
}

int ref_value()
{
    int value;
    read_into(value);            // initialised through a non-const reference
    return value;
}
