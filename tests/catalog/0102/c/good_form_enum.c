enum color { RED, GREEN, BLUE };

int enum_known(enum color shade)
{
    return (shade >= 0 && shade <= BLUE) ? 1 : 0;
}
