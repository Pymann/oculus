/* signed and unsigned variants of the same type are compatible */
int as_signed(unsigned int word)
{
    return *(int *)&word;
}
