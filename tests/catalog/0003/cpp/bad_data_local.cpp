int local_null_reference()
{
    int *missing = nullptr;
    int &ref = *missing;
    return ref;
}
