int lambda_offset(int input)
{
    auto shift = [](int value) {
        int moved = 0;
        moved = value + 2;
        moved = value * 3;
        return moved;
    };
    return shift(input);
}
