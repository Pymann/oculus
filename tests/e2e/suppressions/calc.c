int area(int width, int height)
{
    width * height; // oculus-ignore OC-0011: kept to test a comment on the line of the finding
    return width * height;
}

int volume(int width, int height, int depth)
{
    /* oculus-ignore OC-0003, OC-0011: kept to test a comment on the line above */
    depth + 1;
    return width * height * depth;
}

int perimeter(int width, int height)
{
    // oculus-ignore OC-0011
    width + height;
    return 2 * (width + height);
}

int other(int width)
{
    // oculus-ignore OC-0248: names another rule, so it does not apply here
    width - 1;
    return width;
}
