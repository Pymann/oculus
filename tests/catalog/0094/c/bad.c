int next_id(void);

void make(void)
{
    int ids[2] = { next_id(), next_id() };
    (void)ids;
}
