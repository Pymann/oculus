bool lambda_order()
{
    static char inbox[16];
    static char outbox[16];
    auto order = []() { return inbox >= outbox; };
    return order();
}
