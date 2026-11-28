static int cost(int code)
{
    int result = 0;
    switch (code) {
    case 1:
    case 2:
        result = 10;
        break;
    default:
        break;
    }
    return result;
}
