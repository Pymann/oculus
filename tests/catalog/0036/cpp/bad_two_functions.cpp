int first_count()
{
    struct Funcs {
        static int one() { return 1; }
    };
    return Funcs::one();
}

int second_count()
{
    struct Funcs {
        static int two() { return 2; }
    };
    return Funcs::two();
}
