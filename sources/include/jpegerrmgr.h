/* the error manager the interface tool hands libjpeg (example.c's my_error_mgr): error_exit longjmps to it */
#ifndef JPEGERRMGR_H
#define JPEGERRMGR_H

#include <setjmp.h>

struct my_error_mgr {
  struct jpeg_error_mgr pub;
  jmp_buf setjmp_buffer;
};

typedef struct my_error_mgr * my_error_ptr;

#endif
