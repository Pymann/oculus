namespace tools {
int run()
{
    return 0;
}
}

int main()
{
    int result = 1;
    try {
        result = tools::run();
    } catch (...) {
        result = 1;
    }
    return result;
}
