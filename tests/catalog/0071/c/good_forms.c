char shift(char letter, int count)
{
    char next = letter + count;
    char before = letter - 1;
    int distance = letter - 'a';
    int scaled = (letter - 'a') * 2;      /* the distance is a number */
    return (char)(next + (before - next) + distance + scaled);
}
