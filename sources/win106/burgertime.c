// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib TkTimeManager */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

static const char *WeekDays[7] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static const char *Months[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

/* "Sunday, January 1, 2003" */
void TimeDateDateStringVerbose(char *Output, const TimeDate_t *Input)
{
    Word Number;

    Number = Input->DayOfWeek;
    if (Number >= 7)
        Number = 0;
    strcpy(Output, WeekDays[Number]);
    strcat(Output, ", ");
    Number = Input->Month - 1;
    if (Number >= 12)
        Number = 0;
    strcat(Output, Months[Number]);
    Output += strlen(Output);
    Output[0] = ' ';
    Output = LongWordToAscii(Input->Day, Output + 1);
    Output[0] = ',';
    Output[1] = ' ';
    LongWordToAscii(Input->Year, Output + 2);
}
