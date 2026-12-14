class MethodBudget {
public:
    int doubled() const
    {
        return limit_ * 2;
    }

private:
    static const int limit_ = 2000000000;
};

int method_doubled_budget()
{
    MethodBudget budget;
    return budget.doubled();
}
