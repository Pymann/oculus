static const int max_users = 10;

void raise_user_limit()
{
    const_cast<int &>(max_users) = 20;
}
