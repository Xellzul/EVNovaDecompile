#ifndef ATASSERT_H
#define ATASSERT_H

#include "aterrors.h"

/* the library's checks; the macros' names are ours. ASSERT names what must hold and goes on, THROW sets the function's `err'
   and jumps to its `done', TRACE sets `err' and goes on; _AS: `cause' is the reason, `code' is returned; _TEXT: with a message.
   This is the release build: no message is reported, and of an ASSERT only its condition is left */
#define CODE_TEXT(code) 0
#define ASSERT_TEXT(cond, code, text) \
    do { if (!(cond)) ; } while (0)
#define ASSERT_FAIL(code) ASSERT_TEXT(0, code, 0)
#define THROW_TEXT(code, text) \
    do { err = (code); goto done; } while (0)
#define THROW_AS_TEXT(cause, code, text) \
    do { err = (cause); THROW_TEXT(code, text); } while (0)
#define TRACE_TEXT(code, text) (err = (code))
#define TRACE_MSG(text) do { } while (0)
#define ASSERT(cond) ASSERT_TEXT(cond, kATErrBadParameter, kATErrBadParameterText)
#define ASSERT_STATE(cond) ASSERT_TEXT(cond, kATErrBadState, kATErrBadStateText)
#define ASSERT_STATE_TEXT(cond, text) ASSERT_TEXT(cond, kATErrBadState, text)
#define THROW(code) THROW_TEXT(code, CODE_TEXT(code))
#define TRACE(code) TRACE_TEXT(code, CODE_TEXT(code))
#define THROW_AS(cause, code) THROW_AS_TEXT(cause, code, CODE_TEXT(code))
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

#endif
