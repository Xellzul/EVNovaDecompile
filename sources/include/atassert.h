#ifndef ATASSERT_H
#define ATASSERT_H

#include "aterrors.h"

/* the library's checks; the macros' names are ours. An ASSERT names what must hold and goes on, a THROW sets the function's
   `err' and jumps to its `done', a TRACE sets `err' and goes on; _AS: the cause is reported and `code' returned; _TEXT: with a
   text of its own. A release build still evaluates an ASSERT's condition: where
   a call is all that is left of one, the test on its result is a stand-in. AT_DEBUG, our name, is the debug build, which 1.0.0's
   Carbon libraries are but for the sound library: there each check reports its text, the code, the file and the line */
#ifdef AT_DEBUG
extern AT_FUNC void DebugReport(const char *message, long err, const char *file, const char *line, int isThrow,
                        int isAssert);
#define DEBUG_STRING(n) #n
#define DEBUG_LINE(n) DEBUG_STRING(n)
#define DEBUG_REPORT(text, code, isThrow, isAssert) \
    DebugReport(text, err = (code), __FILE__, DEBUG_LINE(__LINE__), isThrow, isAssert)
#define CODE_TEXT(code) code##Text
#define errText 0 /* the system's errors have no text */
#define coreFoundationUnknownErrText 0
#define cfragNoSymbolErrText 0
#define ASSERT_TEXT(cond, code, text) \
    do { if (!(cond)) DEBUG_REPORT(text, code, 0, 1); } while (0)
#define ASSERT_FAIL(code) DEBUG_REPORT(CODE_TEXT(code), code, 0, 1)
#define THROW_TEXT(code, text) \
    do { DEBUG_REPORT(text, code, 1, 0); goto done; } while (0)
#define THROW_AS_TEXT(cause, code, text) \
    do { DEBUG_REPORT(text, cause, 1, 0); err = (code); goto done; } while (0)
#define TRACE_TEXT(code, text) DEBUG_REPORT(text, code, 0, 0)
#define TRACE_AS_TEXT(cause, code, text) \
    do { DEBUG_REPORT(text, cause, 0, 0); err = (code); } while (0)
#define TRACE_MSG(text) DebugReport(text, 0, __FILE__, DEBUG_LINE(__LINE__), 0, 0)
#else
#define CODE_TEXT(code) 0
#define ASSERT_TEXT(cond, code, text) \
    do { if (!(cond)) ; } while (0)
#define ASSERT_FAIL(code) ASSERT_TEXT(0, code, 0)
#define THROW_TEXT(code, text) \
    do { err = (code); goto done; } while (0)
#define THROW_AS_TEXT(cause, code, text) \
    do { err = (cause); THROW_TEXT(code, text); } while (0)
#define TRACE_TEXT(code, text) (err = (code))
#define TRACE_AS_TEXT(cause, code, text) \
    do { err = (cause); TRACE_TEXT(code, text); } while (0)
#define TRACE_MSG(text) do { } while (0)
#endif
#define ASSERT(cond) ASSERT_TEXT(cond, kATErrBadParameter, kATErrBadParameterText)
#define ASSERT_STATE(cond) ASSERT_TEXT(cond, kATErrBadState, kATErrBadStateText)
#define ASSERT_STATE_TEXT(cond, text) ASSERT_TEXT(cond, kATErrBadState, text)
#define THROW(code) THROW_TEXT(code, CODE_TEXT(code))
#define TRACE(code) TRACE_TEXT(code, CODE_TEXT(code))
#define THROW_AS(cause, code) THROW_AS_TEXT(cause, code, CODE_TEXT(code))
#define TRACE_AS(cause, code) TRACE_AS_TEXT(cause, code, CODE_TEXT(code))
#define THROW_IF(cond, code) \
    do { if (cond) THROW(code); } while (0)
#define THROW_IF_TEXT(cond, code, text) \
    do { if (cond) THROW_TEXT(code, text); } while (0)
#define TRACE_IF(cond, code) \
    do { if (cond) TRACE(code); } while (0)
#define TRACE_IF_TEXT(cond, code, text) \
    do { if (cond) TRACE_TEXT(code, text); } while (0)
#define THROW_IF_AS(cond, cause, code) \
    do { if (cond) THROW_AS(cause, code); } while (0)
#define THROW_IF_AS_TEXT(cond, cause, code, text) \
    do { if (cond) THROW_AS_TEXT(cause, code, text); } while (0)
#define THROW_ERR(call) \
    do { int32_t callErr = (call); if (callErr) THROW_TEXT(callErr, 0); } while (0)
#define THROW_ERR_TEXT(call, text) \
    do { int32_t callErr = (call); if (callErr) THROW_TEXT(callErr, text); } while (0)
#define TRACE_ERR(call) \
    do { int32_t callErr = (call); if (callErr) TRACE_TEXT(callErr, 0); } while (0)
#define TRACE_ERR_TEXT(call, text) \
    do { int32_t callErr = (call); if (callErr) TRACE_TEXT(callErr, text); } while (0)
#define THROW_ERR_AS_TEXT(call, code, text) \
    do { int32_t callErr = (call); if (callErr) THROW_AS_TEXT(callErr, code, text); } while (0)
#define THROW_ERR_AS(call, code) \
    do { int32_t callErr = (call); if (callErr) THROW_AS(callErr, code); } while (0)
#define TRACE_ERR_AS(call, code) \
    do { int32_t callErr = (call); if (callErr) TRACE_AS(callErr, code); } while (0)

#endif
