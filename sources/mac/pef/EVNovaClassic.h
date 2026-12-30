/* the prefix of the "EV Nova.ppc" fragment, InterfaceLib */
#define TARGET_API_MAC_OS8 1
#define TARGET_API_MAC_CARBON 0
/* Menus.h has these as Carbon's; Classic links the Monitor Tool's, which return an error */
#define ShowMenuBar ToolboxShowMenuBar
#define HideMenuBar ToolboxHideMenuBar
#include <EVNova1010.h>
#undef ShowMenuBar
#undef HideMenuBar
extern AT_FUNC int32_t ShowMenuBar(void);
extern AT_FUNC int32_t HideMenuBar(void);
