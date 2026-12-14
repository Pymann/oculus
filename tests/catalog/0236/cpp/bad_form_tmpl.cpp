template <typename T>
void cube(T value)
{
    T result = value * value * value;
    result += value;
}

template void cube<int>(int);
