int switch_weight(int kind)
{
    int weight;
    switch (kind) {
    case 0:
        weight = 1;
        break;
    case 1:
        weight = 5;
        break;
    default:
        weight = 0;
        break;
    }
    return weight * 2;
}
