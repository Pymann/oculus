static char *elem_names[] = {"north", "south", "east", "west"};

void elem_capitalise(int index)
{
    if (index >= 0 && index < 4) {
        elem_names[index][0] = 'X';
    }
}
