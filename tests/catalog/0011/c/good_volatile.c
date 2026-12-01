extern volatile unsigned int status_register;

void clear_status(void)
{
    (void)status_register;   /* reading the register clears it */
}
