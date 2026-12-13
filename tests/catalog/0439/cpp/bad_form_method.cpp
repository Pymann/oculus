class Budget {
public:
    int cents() const
    {
        const double total = 3e12;
        return static_cast<int>(total);
    }
};

int method_cents(const Budget &budget)
{
    return budget.cents();
}
