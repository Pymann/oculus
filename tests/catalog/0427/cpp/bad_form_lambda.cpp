static const int lambda_depth = 4;

void lambda_deepen()
{
    auto bump = [](const int &depth) {
        int &writable = const_cast<int &>(depth);
        writable += 1;
    };
    bump(lambda_depth);
}
