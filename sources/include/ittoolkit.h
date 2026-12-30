/* the interface tool's calls between its files */
#ifndef ITTOOLKIT_H
#define ITTOOLKIT_H

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "ambrosia.h"
#include "drawtool.h"
#include "atcharset.h"

#define kIndexFile "index.iml"

#ifdef IT_UNICODE
#define kNameW L"NAME"
#define IndirectNormalizeEncoding IndirectNormalizeUnicode /* the markup is read as UTF-16 */
#endif

extern AT_FUNC int32_t FT_PathCurrent(const char *first, const char *second);

/* the state */
#if TARGET_OS_MAC
extern unsigned char gIT_Appearance;             /* Gestalt has the Appearance Manager */
extern unsigned char gIT_InternetConfig;
extern OSErr (*gIT_SetControlData)(ControlHandle control, short part, ResType tag, int32_t size, void *data);
extern struct ITSoundNode *gIT_SoundList;
#endif
#ifdef IT_UNICODE
extern char gIT_LanguageHint[256];
#endif

/* the system's events */
#if TARGET_OS_MAC
extern AT_FUNC int32_t IT_HandleMacEvent(EventRecord *event, short edit, short *cursor);
#else
extern unsigned char IT_HandleWinEvent(HWND hwnd, HDC dc, UINT msg, WPARAM wParam,
                                       int32_t lParam, int32_t *result);
extern LRESULT __stdcall IT_WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
#endif

/* the markup tree */
extern int32_t PT_ParseTreeLoad(void **text, const char *rawTags, const char *emptyTags,
                         void **errors, ITElement **out);
extern ITElement *PT_ParseTreeRemove(ITElement *root, ITElement *node, unsigned char dispose,
                                     unsigned char subtree);
extern ITElement *_IT_ParseTreeFindParentTag(ITElement *root, ITElement *element, const char *tag);
extern ITElement *_IT_ParseTreeFindThisData(ITElement *e, const char *text);
extern ITElement *_IT_ParseTreeFindNextData(ITElement *root, ITElement *node);
extern void _IT_ParseTreeGetFontAttributes(ITElement *root, ITElement *element, char **face, int32_t *size,
                                           int32_t *style, ITColor *color, char **href);
extern int32_t _IT_ParseAttributeGetAlign(unsigned char wide, const char *s);
extern unsigned char _IT_ParseAttributeGetFlag(unsigned char wide, const char *s);

/* index.iml: a folder's interface files by language */
#ifdef IT_UNICODE
extern int32_t PT_LocalizationLoad(int32_t where, const char *file, ITElement **index, ITElement **root);
extern void PT_LocalizationDispose(ITElement *index);
extern int32_t PT_InterfaceCount(ITElement *index, const char *name);
extern int32_t PT_InterfaceIndex(ITElement *index, const char *name, ULong n, char *href, char *language, char *iso,
                                 unsigned short *title);
#endif

/* a page file's pages */
extern ITPageTable *_IT_PageListCreate(ITElement *root);
extern ITPage *_IT_GetPageByName(ITPageTable *table, const char *name);
extern ITPage *_IT_GetPageByIndex(ITPageTable *table, ULong index);

/* windows */
extern AT_FUNC int32_t IT_ViewCreate(DTSysWindow hwnd, ITRect *bounds, ITWindowProc proc, int32_t refcon,
                                     void *script, WindowNode **out);
extern AT_FUNC WindowNode *IT_WindowFindView(DTSysWindow hwnd);
AT_FUNC int32_t IT_ViewGoToPage(void *windowRef, const char *name);
extern void _IT_ViewUnload(WindowNode *window);
extern int32_t _IT_ViewInvalidate(WindowNode *window);
extern int32_t _IT_ViewSetRect(WindowNode *window, const ITRect *bounds);
extern int32_t _IT_ViewSetEnabled(WindowNode *window, unsigned char visible, unsigned char enabled);
extern int32_t _IT_ViewGetFocus(WindowNode *window, ITControl **control, int32_t *index, void **item);
unsigned char _IT_ViewValidateFocus(WindowNode *window, WindowNode *self);
extern int32_t _IT_ViewHandleHit(WindowNode *window, void *item, ITClick *click);
extern int32_t _IT_ViewGetItemColor(WindowNode *window, void *item, ITColor *fore, ITColor *back,
                                     unsigned char *hit);
#if TARGET_OS_MAC
extern pascal void _IT_ViewEraseRect(signed char verb, const Rect *r);
extern pascal void _IT_ViewEraseRgn(signed char verb, RgnHandle rgn);
extern void _IT_SoundDispose(unsigned char wait);
#endif

/* a window's items */
ITControlList *_IT_ItemListCreate(WindowNode *window, ITElement *first);
void _IT_ItemListDispose(WindowNode *window, ITControlList *list);
int32_t _IT_GetItemIndex(ITControlList *list, ITControl *control);
int32_t _IT_GetObjectItem(WindowNode *window, ITControlList *list, void *item, WindowNode **ownerOut,
                  ITControl **controlOut);
int32_t _IT_ItemListQueryFocus(WindowNode *window, ITControlList *list, void **items);
int32_t _IT_ItemListHandleIdle(WindowNode *window, ITControlList *list);
int32_t _IT_ItemListHandleKey(WindowNode *window, ITControlList *list, ITKeyEvent *key,
                  ITClick *click);
int32_t _IT_ItemListHandleEdit(WindowNode *window, ITControlList *list, short event, ITClick *click);
int32_t _IT_ItemListHandleClick(WindowNode *window, ITControlList *list, ITInputEvent *event,
                  ITClick *click);
int32_t _IT_ItemListHandleTest(WindowNode *window, ITControlList *list, void *item, unsigned char *hit);
int32_t _IT_ItemListHandleDraw(WindowNode *window, ITControlList *list, const ITRect *area);
int32_t _IT_ItemListHandleActivate(WindowNode *window, ITControlList *list, unsigned char active);
int32_t _IT_ItemListHandleCursor(WindowNode *window, ITControlList *list, ITInputEvent *event,
                  short *cursor);
int32_t _IT_ItemExecute(WindowNode *window, ITControl *control, const char *link);
int32_t _IT_GetItemColor(WindowNode *window, ITControlList *list, void *item, ITColor *fore, ITColor *back,
                  unsigned char *hit);
AT_FUNC int32_t IT_ViewGetItemCount(void *windowRef);
extern AT_FUNC int32_t IT_ViewGetItemRect(void *windowRef, ULong index, ITRect *r);
extern AT_FUNC int32_t IT_ViewSetItemRect(void *windowRef, ULong index, ITRect *r);
extern AT_FUNC int32_t IT_ViewGetItemEnabled(void *windowRef, ULong index, unsigned char *enabled);

/* what an item's handler asks of its window */
extern AT_FUNC int32_t IT_ItemCallbackDrawRect(void *unused, const ITRect *area);
extern AT_FUNC int32_t IT_ItemCallbackGrabFocus(void *item);
extern AT_FUNC int32_t IT_ItemCallbackGetImage(const char *name, ITImage **image, ITImage **mask,
                                               ITTransparent *trans);
extern AT_FUNC void IT_ItemCallbackGetFont(char **face, int32_t *size, int32_t *style, ITColor *color,
                                           char **href);
#if NOVA_VER <= 10008
extern AT_FUNC char *IT_ItemCallbackGetNextRun(const char *after, char **face, int32_t *size, int32_t *style,
                                               ITColor *color, char **href);
extern AT_FUNC ITElement *IT_ItemCallbackGetNextNode(ITElement *after, char **face, int32_t *size,
                                                     int32_t *style, ITColor *color, char **href);
#else
extern AT_FUNC char *IT_ItemCallbackGetNextRun(const char *after, char **face, int32_t *size, int32_t *style,
                                               ITColor *color, char **href, ULong *order);
extern AT_FUNC ITElement *IT_ItemCallbackGetNextNode(ITElement *after, char **face, int32_t *size,
                                                     int32_t *style, ITColor *color, char **href,
                                                     ULong *order);
#endif
#ifdef IT_UNICODE
extern ULong IT_ItemCallbackGetLanguageCount(void);
extern int32_t IT_ItemCallbackGetLanguageIndex(char *code, unsigned short *name);
extern unsigned char IT_ItemCallbackGetLanguageNameByIndex(ULong index, char *code);
extern unsigned char IT_ItemCallbackGetLanguageTitleByIndex(ULong index, unsigned short *name);
#endif

#endif
