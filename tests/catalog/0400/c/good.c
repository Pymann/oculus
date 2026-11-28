int fill(int count)
{
    if ((count <= 0) || (count > 256)) {
        return 0;
    }
    int values[count];
    values[0] = 1;
    return values[0];
}
