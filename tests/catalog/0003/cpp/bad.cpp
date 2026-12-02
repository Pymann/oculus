void wrong_delete()
{
    int *many = new int[3];
    delete many;
}

int null_reference()
{
    int &ref = *(int *)0;
    return ref;
}
