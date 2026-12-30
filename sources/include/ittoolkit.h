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

extern int32_t FT_PathCurrent(const char *first, const char *second);

/* the system's events */
extern unsigned char IT_HandleWinEvent(HWND hwnd, HDC dc, UINT msg, WPARAM wParam,
                                       int32_t lParam, int32_t *result);
extern LRESULT __stdcall IT_WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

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

/* a page file's pages */
extern ITPageTable *_IT_PageListCreate(ITElement *root);
extern ITPage *_IT_GetPageByName(ITPageTable *table, const char *name);
extern ITPage *_IT_GetPageByIndex(ITPageTable *table, ULong index);

/* windows */
extern int32_t IT_ViewCreate(DTSysWindow hwnd, ITRect *bounds, ITWindowProc proc, int32_t refcon,
                                     void *script, WindowNode **out);
extern WindowNode *IT_WindowFindView(DTSysWindow hwnd);
int32_t IT_ViewGoToPage(void *windowRef, const char *name);
extern void _IT_ViewUnload(WindowNode *window);
extern int32_t _IT_ViewInvalidate(WindowNode *window);
extern int32_t _IT_ViewSetRect(WindowNode *window, const ITRect *bounds);
extern int32_t _IT_ViewSetEnabled(WindowNode *window, unsigned char visible, unsigned char enabled);
extern int32_t _IT_ViewGetFocus(WindowNode *window, ITControl **control, int32_t *index, void **item);
unsigned char _IT_ViewValidateFocus(WindowNode *window, WindowNode *self);
extern int32_t _IT_ViewHandleHit(WindowNode *window, void *item, ITClick *click);
extern int32_t _IT_ViewGetItemColor(WindowNode *window, void *item, ITColor *fore, ITColor *back,
                                     unsigned char *hit);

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
int32_t IT_ViewGetItemCount(void *windowRef);
extern int32_t IT_ViewGetItemRect(void *windowRef, ULong index, ITRect *r);
extern int32_t IT_ViewSetItemRect(void *windowRef, ULong index, ITRect *r);
extern int32_t IT_ViewGetItemEnabled(void *windowRef, ULong index, unsigned char *enabled);

/* what an item's handler asks of its window */
extern int32_t IT_ItemCallbackDrawRect(void *unused, const ITRect *area);
extern int32_t IT_ItemCallbackGrabFocus(void *item);
extern int32_t IT_ItemCallbackGetImage(const char *name, ITImage **image, ITImage **mask,
                                               ITTransparent *trans);
extern void IT_ItemCallbackGetFont(char **face, int32_t *size, int32_t *style, ITColor *color,
                                           char **href);
extern char *IT_ItemCallbackGetNextRun(const char *after, char **face, int32_t *size, int32_t *style,
                                               ITColor *color, char **href, ULong *order);
extern ITElement *IT_ItemCallbackGetNextNode(ITElement *after, char **face, int32_t *size,
                                                     int32_t *style, ITColor *color, char **href,
                                                     ULong *order);

#endif
