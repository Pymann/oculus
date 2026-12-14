void branch_release(bool reuse)
{
    int *single = new int(5);
    if (reuse) {
        *single = 6;
    } else {
        delete[] single;
        return;
    }
    delete single;
}
