/* Returns the area; the caller checks for overflow. */
int area(int width, int height)
{
    // Keep the order: width first, then height.
    // See area(); it does the same.
    /* x = 1 */
    /* TODO: handle negative values; */
    /* struct { int x; } */
    // Usage:
    //   int size = area(2, 3);
    //   print(size);
    // Get rid of the first bit;
    return width * height;
}
