static int cost(int code)
{
    int result = 0;
    switch (code) {
    case 1:
        result = 5;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
