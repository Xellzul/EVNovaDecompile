/* how pressing the trial reminder is, 1 to 3 */
#ifndef RT3BADNESS_INC
#define RT3BADNESS_INC

#define kLevel2Days         30
#define kLevel2Hours        6
#define kLevel3Days         60
#define kLevel3Hours        12

static int32_t _RT3_CalcBadness(void)
{
    int32_t level = 1;
    ULong days;
    ULong hours;

    days = RT3_GetDaysHad();
    hours = RT3_GetHoursUsed();
    if (days > kLevel2Days && hours > kLevel2Hours)
        level++;
    if (days > kLevel3Days && hours > kLevel3Hours)
        level++;
    return level;
}

#endif
