#ifndef QTERRORS_H
#define QTERRORS_H

/* QuickTime's headers have noErr as an enum constant, where the port's own have a macro up to 1.0.6 */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#undef noErr
enum { noErr = 0 };
#endif

#endif
