int forms(char letter, char other, int count)
{
    int sum = letter + other;
    int back = count - letter;
    int part = letter % 4;
    int flip = -letter;
    return sum + back + part + flip;
}
