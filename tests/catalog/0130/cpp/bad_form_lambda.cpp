int lambda_sum()
{
    int values[5] = { 1, 2, 3, 4, 5 };
    auto total = [&values]() {
        int sum = 0;
        for (int index = 1; index <= 5; index++) {
            sum += values[index];
        }
        return sum;
    };
    return total();
}
