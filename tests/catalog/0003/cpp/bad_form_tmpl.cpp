template <typename T>
void destroy_all(T *items)
{
    delete[] items;
}

void tmpl_drop_one()
{
    double *value = new double(1.5);
    destroy_all(value);
}
