/* IJG libjpeg 6b jchuff.h, Copyright (C) 1991-1997, Thomas G. Lane; licence in jpeglib.h; altered:
   comments and other builds' #if branches removed */
#define MAX_COEF_BITS 10

typedef struct {
  unsigned int ehufco[256];
  char ehufsi[256];
} c_derived_tbl;

EXTERN(void) jpeg_make_c_derived_tbl
	JPP((j_compress_ptr cinfo, boolean isDC, int tblno,
	     c_derived_tbl ** pdtbl));

EXTERN(void) jpeg_gen_optimal_table
	JPP((j_compress_ptr cinfo, JHUFF_TBL * htbl, int32_t freq[]));
