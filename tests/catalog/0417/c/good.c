static int pick(int code)
{
    int shared = 5;
    int result = 0;
    switch (code) {
    case 1:
        result = shared;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
