struct Item {
    int value;
};

void replace(Item *&slot);

int last_value(Item *item)
{
    const int value = item->value;
    delete item;
    return value;
}

/* bound to a reference: the callee may store a new pointer */
int replaced(Item *item)
{
    delete item;
    replace(item);
    return item->value;
}
