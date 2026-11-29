int next_id(void);

void make(void)
{
    int first = next_id();
    int second = next_id();
    int ids[2] = { first, second };
    (void)ids;
}
