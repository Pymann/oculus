static int fill(int count)
{
    int result = 0;
    if ((count > 0) && (count <= 256)) {
        int values[count];
        values[0] = 1;
        result = values[0];
    }
    return result;
}
