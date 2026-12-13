const char *switch_unit_name(int unit, int plural)
{
    char name[16] = "unit";
    switch (unit) {
    case 0:
        return "second";
    case 1:
        name[0] = plural ? 'M' : 'm';
        return name;
    default:
        return "unknown";
    }
}
