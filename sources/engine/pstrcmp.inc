/* pstrcmp's body, for engineutils.c, which has the function at two places */
{
    short i;

    if (a[0] != b[0])
        return -1;
    /* BUG: compares only the lengths, so a message exactly as long as a jump warning is wiped off the
       screen like it */
    for (i = 0; i < (a[0] && b[0]); i++) {
        if (a[i] != b[i])
            return -1;
    }
    return 0;
}
