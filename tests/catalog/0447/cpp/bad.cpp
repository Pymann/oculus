struct Item {
    int value;
};

int last_value(Item *item)
{
    delete item;
    return item->value;
}
