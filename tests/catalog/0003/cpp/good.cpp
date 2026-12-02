void right_delete()
{
    int *many = new int[3];
    delete[] many;
    int *one = new int(1);
    delete one;
}

int checked_reference(int *pointer)
{
    if (pointer == nullptr) {
        return 0;
    }
    int &ref = *pointer;
    return ref;
}
