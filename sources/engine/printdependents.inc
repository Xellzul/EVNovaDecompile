/* print_dependents's body, for profile.c, which has the function at two places */
{
    ProfileInt i;

    for (i = 0; i < depth * 2; i++)
        fprintf(f, " ");
    fprintf(f, "%s:", name[slot]);
    for (i = strlen(name[slot]) + depth * 2; i < 32; i++)
        fprintf(f, " ");
    fprintf(f, " %8i iterations  %8i ms  %8.1f ms average",
            iterations[slot], totalMilliseconds[slot],
            totalMilliseconds[slot] / (float)iterations[slot]);
    if (dependency[slot] != -1) {
        for (i = 0; i < (depth + 1) * 2; i++)
            fprintf(f, " ");
        fprintf(f, "(%.1f%%)",
#if !TARGET_OS_MAC && NOVA_VER <= 10006
                totalMilliseconds[slot] * 100.0f / (float)totalMilliseconds[dependency[slot]]);
#else
                totalMilliseconds[slot] * 100.0 / (float)totalMilliseconds[dependency[slot]]);
#endif
    }
    fprintf(f, "\n");
    done[slot] = 1;
    for (i = 0; i < kProfileSlots; i++) {
        if (done[i] == 0 && dependency[i] == slot)
            print_dependents(f, i, depth + 1);
    }
}
