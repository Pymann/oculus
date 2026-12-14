typedef int (*visit_fn)(int *item);

static int show_item(int *item)   /* signature fixed by visit_fn */
{
    return *item;
}

static int bump_item(int *item)
{
    return ++*item;
}

int callback_visit(int *item, int bump)
{
    visit_fn visit = bump ? bump_item : show_item;
    return visit(item);
}
