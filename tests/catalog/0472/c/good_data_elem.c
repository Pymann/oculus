static void elem_capitalise_all(void)
{
    char names[4][8] = {"north", "south", "east", "west"};
    for (int index = 0; index < 4; ++index) {
        names[index][0] = 'X';
    }
}
