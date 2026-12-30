// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* JPEG files through libjpeg 6b */

#include <setjmp.h>
#include "burgertypes.h"
#include "jinclude.h"
#include "jpeglib.h"
#include "jversion.h"
#include "jerror.h"
#include "jpegerrmgr.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

#define JMESSAGE(code,string) string ,

const char * const jpeg_std_message_table[] = {
#include "jerror.h"
  NULL
};

#define kJfifMinSize        11
#define kFormatJpeg         0x4a504547 /* 'JPEG' */
#define kImageDepth         32

/* jdatadst.c's destination manager, writing the savers' memory stream */
typedef struct {
  struct jpeg_destination_mgr pub;
  ITStream * stream;
  JOCTET * buffer;
} my_destination_mgr;

typedef my_destination_mgr * my_dest_ptr;

#define OUTPUT_BUF_SIZE 4096

/* jdatadst.c */
METHODDEF(void)
init_destination (j_compress_ptr cinfo)
{
  my_dest_ptr dest = (my_dest_ptr) cinfo->dest;
  int32_t err;

  err = 0;
  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(dest != 0);
  ASSERT_STATE(dest->buffer != 0);
  ASSERT_STATE(dest->stream != 0);
}

METHODDEF(boolean)
empty_output_buffer (j_compress_ptr cinfo)
{
  my_dest_ptr dest = (my_dest_ptr) cinfo->dest;
  int32_t err = 0;

  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(dest != 0);
  ASSERT_STATE(dest->buffer != 0);
  ASSERT_STATE(dest->stream != 0);
  THROW_ERR(DT_BufferWrite(dest->stream, dest->buffer, OUTPUT_BUF_SIZE));
  dest->pub.next_output_byte = dest->buffer;
  dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
done:
  if (err != 0)
    ERREXIT(cinfo, JERR_FILE_WRITE);
  return TRUE;
}

METHODDEF(void)
term_destination (j_compress_ptr cinfo)
{
  my_dest_ptr dest = (my_dest_ptr) cinfo->dest;
  int32_t err = 0;

  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(dest != 0);
  ASSERT_STATE(dest->buffer != 0);
  ASSERT_STATE(dest->stream != 0);
  if (dest->pub.free_in_buffer != OUTPUT_BUF_SIZE)
    THROW_ERR(DT_BufferWrite(dest->stream, dest->buffer, OUTPUT_BUF_SIZE - dest->pub.free_in_buffer));
done:
  if (err != 0)
    ERREXIT(cinfo, JERR_FILE_WRITE);
}

/* jdatasrc.c's source manager, on an ITStream */
typedef struct {
  struct jpeg_source_mgr pub;
  ITStream * stream;
  JOCTET * buffer;
  boolean start_of_file;
} my_source_mgr;

typedef my_source_mgr * my_src_ptr;

#define INPUT_BUF_SIZE  4096

// FUNCTION: EVNOVA 0x0051435a
#line 154
METHODDEF(void)
init_source (j_decompress_ptr cinfo)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;
  int32_t err;

  err = 0;
  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(src != 0);


  ASSERT_STATE(src->buffer != 0);
  ASSERT_STATE(src->stream != 0);
  src->start_of_file = TRUE;
}

/* an error of the stream is reported as JERR_INPUT_EMPTY */
// FUNCTION: EVNOVA 0x0051436e
#line 178
METHODDEF(boolean)
fill_input_buffer (j_decompress_ptr cinfo)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;
  int32_t err = 0;
  size_t nbytes;

  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(src != 0);


  ASSERT_STATE(src->buffer != 0);
  ASSERT_STATE(src->stream != 0);
  nbytes = src->stream->size - src->stream->pos;
  if (nbytes > INPUT_BUF_SIZE)
    nbytes = INPUT_BUF_SIZE;
  if (nbytes != 0) {
#line 199
    THROW_ERR(DT_BufferRead(src->stream, src->buffer, nbytes));
  } else {
    if (src->start_of_file) /* Treat empty input file as fatal error */
      ERREXIT(cinfo, JERR_INPUT_EMPTY);
    WARNMS(cinfo, JWRN_JPEG_EOF);
    /* Insert a fake EOI marker */
    src->buffer[0] = 0xFF;
    src->buffer[1] = JPEG_EOI;
    nbytes = 2;
  }
  src->pub.next_input_byte = src->buffer;
  src->pub.bytes_in_buffer = nbytes;
  src->start_of_file = FALSE;
done:
  if (err != 0)
    ERREXIT(cinfo, JERR_INPUT_EMPTY);
  return TRUE;
}

// FUNCTION: EVNOVA 0x0051440b
#line 224
METHODDEF(void)
skip_input_data (j_decompress_ptr cinfo, int32_t num_bytes)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;
  int32_t err;

  err = 0;
  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(src != 0);


  ASSERT_STATE(src->buffer != 0);
  ASSERT_STATE(src->stream != 0);

  if (num_bytes > 0) {
    while (num_bytes > (int32_t) src->pub.bytes_in_buffer) {
      num_bytes -= src->pub.bytes_in_buffer;
       fill_input_buffer(cinfo);
    }
    src->pub.next_input_byte += (size_t) num_bytes;
    src->pub.bytes_in_buffer -= (size_t) num_bytes;
  }
}

// FUNCTION: EVNOVA 0x0051443e
#line 254
METHODDEF(void)
term_source (j_decompress_ptr cinfo)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;
  int32_t err;

  err = 0;
  ASSERT_STATE(cinfo != 0);
  ASSERT_STATE(src != 0);


  ASSERT_STATE(src->buffer != 0);
  ASSERT_STATE(src->stream != 0);
}

// FUNCTION: EVNOVA 0x0051444a
METHODDEF(void)
error_exit (j_common_ptr cinfo)
{
  my_error_ptr myerr = (my_error_ptr) cinfo->err;
  int32_t err = 0;

  if (myerr->pub.output_message != NULL)
    (*myerr->pub.output_message) (cinfo);
  longjmp(myerr->setjmp_buffer, myerr->pub.msg_code ? myerr->pub.msg_code : 1);
}

// FUNCTION: EVNOVA 0x0051447d
#line 294
METHODDEF(void)
output_message (j_common_ptr cinfo)
{
  struct jpeg_error_mgr * err = cinfo->err;
  char buffer[JMSG_LENGTH_MAX] = "";

  if (err->format_message != NULL)
    (*err->format_message) (cinfo, buffer);
  TRACE_MSG(buffer);
}

/* Only the first warning is shown; num_warnings stays 0 */
// FUNCTION: EVNOVA 0x005144b6
METHODDEF(void)
emit_message (j_common_ptr cinfo, int msg_level)
{
  struct jpeg_error_mgr * err;
  unsigned char show;

  err = cinfo->err;
  show = FALSE;

  if (msg_level < 0 && !err->num_warnings)
    show = TRUE;
  if (show && err->output_message != NULL)
    (*err->output_message) (cinfo);
}

// FUNCTION: EVNOVA 0x005144df
METHODDEF(void)
format_message (j_common_ptr cinfo, char * buffer)
{
  struct jpeg_error_mgr * err = cinfo->err;
  int32_t e = 0;
  const char * msgtext = NULL;

  if (err->msg_code > 0 && err->msg_code <= err->last_jpeg_message) {
    msgtext = err->jpeg_message_table[err->msg_code];
  } else if (err->addon_message_table != NULL &&
         err->msg_code >= err->first_addon_message &&
         err->msg_code <= err->last_addon_message) {
    msgtext = err->addon_message_table[err->msg_code - err->first_addon_message];
  }

  if (msgtext == NULL) {
    err->msg_parm.i[0] = err->msg_code;
    msgtext = err->jpeg_message_table[0];
  }

  if (StringFindString(msgtext, "%s") != NULL)
    StringFormatSafe(buffer, JMSG_LENGTH_MAX, msgtext, err->msg_parm.s);
  else
    StringFormatSafe(buffer, JMSG_LENGTH_MAX, msgtext,
        err->msg_parm.i[0], err->msg_parm.i[1],
        err->msg_parm.i[2], err->msg_parm.i[3],
        err->msg_parm.i[4], err->msg_parm.i[5],
        err->msg_parm.i[6], err->msg_parm.i[7]);
}

// FUNCTION: EVNOVA 0x00514582
METHODDEF(void)
reset_error_mgr (j_common_ptr cinfo)
{
  struct jpeg_error_mgr * err = cinfo->err;

  err->msg_code = 0;
  err->num_warnings = 0;
}

// FUNCTION: EVNOVA 0x00514593
static struct jpeg_error_mgr *
init_error (struct jpeg_error_mgr * err)
{
  err->error_exit = error_exit;
  err->emit_message = emit_message;
  err->output_message = output_message;
  err->format_message = format_message;
  err->reset_error_mgr = reset_error_mgr;

  err->trace_level = 0;
  err->num_warnings = 0;
  err->msg_code = 0;

  err->jpeg_message_table = jpeg_std_message_table;
  err->last_jpeg_message =  JMSG_LASTMSGCODE - 1;

  err->addon_message_table = NULL;
  err->first_addon_message = 0;
  err->last_addon_message = 0;

  return err;
}

/* SOI and APP0 markers, "JFIF" at 6 */
// FUNCTION: EVNOVA 0x005145ed
unsigned char JPEG_CheckFileType(const void *buffer, ULong size)
{
    const unsigned char *data = buffer;

    if (size >= kJfifMinSize && data[0] == 0xff && data[2] == 0xff && data[6] == 'J' &&
        data[7] == 'F' && data[8] == 'I' && data[9] == 'F' && data[10] == 0)
        return 1;
    return 0;
}

/* into a new 32-bit image */
// FUNCTION: EVNOVA 0x00514627
#line 409
int32_t JPEG_Decode(ITStream *stream, ITImage **imageOut, ITImage **maskOut,
                  ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    int32_t e;
    ULong y;
    ULong x;
    unsigned char locked;
    JSAMPROW scan;
    struct jpeg_decompress_struct cinfo;
    struct my_error_mgr jerr;
    ITRect bounds;
    my_src_ptr src;
    ITColor *pixels;

    err = 0;
    e = 0;
    src = NULL;
    pixels = NULL;
    scan = NULL;
    locked = 0;
    ASSERT(stream != 0);
    ASSERT(imageOut != 0);
    *imageOut = NULL;
    if (maskOut != NULL)
        *maskOut = NULL;
    if (trans != NULL)
        DT_AlphaInfoDefaults(trans);
    if (bg != NULL)
        DT_FileInfoDefaults(bg);
    /* BUG: clears a decompress struct with the smaller compress struct's size */
    MemoryClear(&cinfo, sizeof(struct jpeg_compress_struct));
    MemoryClear(&jerr, sizeof(jerr));
    e = setjmp(jerr.setjmp_buffer);
    if (e != 0) {


        THROW_IF_AS(e == JERR_OUT_OF_MEMORY, e, kATErrNoMemory);
        THROW_AS(e, kDTErrBadImage);
    }
    cinfo.err = init_error(&jerr.pub);
    jpeg_create_decompress(&cinfo);



    THROW_IF((src = MemoryAllocate(sizeof(my_source_mgr))) == NULL, kATErrNoMemory);
    MemoryClear(src, sizeof(my_source_mgr));

    THROW_IF((src->buffer = MemoryAllocate(INPUT_BUF_SIZE)) == NULL, kATErrNoMemory);
    src->pub.init_source = init_source;
    src->pub.fill_input_buffer = fill_input_buffer;
    src->pub.skip_input_data = skip_input_data;
    src->pub.resync_to_restart = jpeg_resync_to_restart;
    src->pub.term_source = term_source;
    src->stream = stream;
    src->pub.bytes_in_buffer = 0;
    src->pub.next_input_byte = NULL;
    cinfo.src = &src->pub;

    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    DT_SetRect(&bounds, 0, 0, cinfo.output_width, cinfo.output_height);
#line 480
    THROW_IF((*imageOut = DT_ImageCreate(&bounds, kImageDepth, NULL)) == NULL, kATErrNoMemory);
    THROW_ERR(DT_ImageLock(*imageOut, NULL, NULL, NULL));
    locked = 1;
    if (bg != NULL) {
        bg->format = kFormatJpeg;
        bg->gamma = cinfo.output_gamma;
    }
#line 492
    THROW_IF((pixels = MemoryAllocate(cinfo.output_width * sizeof(ITColor))) == NULL, kATErrNoMemory);


    THROW_IF((scan = MemoryAllocate(cinfo.output_width * cinfo.output_components)) == NULL, kATErrNoMemory);

    for (y = 0; y < cinfo.image_height; y++) {
#line 501
        TRACE_IF(jpeg_read_scanlines(&cinfo, &scan, 1) == 0, kDTErrInternal);
        for (x = 0; x < cinfo.image_width; x++) {
            pixels[x].alpha = 0xff;
            pixels[x].red = scan[x * 3];
            pixels[x].green = scan[x * 3 + 1];
            pixels[x].blue = scan[x * 3 + 2];
        }
        DT_ImageSetRawColors(*imageOut, NULL, y, pixels);
    }
    jpeg_finish_decompress(&cinfo);
done: /* BUG: after an error *imageOut stays, half read */
    jpeg_destroy_decompress(&cinfo);
    if (locked)
        DT_ImageUnlock(*imageOut, NULL);
    if (scan != NULL)
        MemoryDeallocate(scan);
    if (pixels != NULL)
        MemoryDeallocate(pixels);
    if (src != NULL) {
        if (src->buffer != NULL)
            MemoryDeallocate(src->buffer);
        MemoryDeallocate(src);
    }
    return err;
}

/* save an image as a JPEG on a stream */
int32_t JPEG_Encode(ITStream *stream, ITImage *image, ITImage *mask, ITTransparent *trans, ITBackground *bg)
{
    int32_t err;
    int32_t e;
    my_dest_ptr dest;
    ULong x;
    ULong y;
    unsigned char locked;
    JSAMPROW scan;
    struct jpeg_compress_struct cinfo;
    struct my_error_mgr jerr;
    ITRect bounds;
    ITColor color;

    err = 0;
    e = 0;
    dest = NULL;
    scan = NULL;
    locked = 0;
    ASSERT(stream != NULL);
    ASSERT(image != NULL);
    MemoryClear(&cinfo, sizeof(cinfo));
    MemoryClear(&jerr, sizeof(jerr));
    THROW_ERR(DT_ImageLock(image, NULL, NULL, NULL));
    locked = 1;
    DT_ImageGetRect(image, &bounds);
    e = setjmp(jerr.setjmp_buffer);
    if (e != 0) {
        THROW_IF_AS(e == JERR_OUT_OF_MEMORY, e, kATErrNoMemory);
        THROW_AS(e, kDTErrInternal);
    }
    cinfo.err = init_error(&jerr.pub);
    jpeg_create_compress(&cinfo);

    THROW_IF((dest = MemoryAllocate(sizeof(my_destination_mgr))) == NULL, kATErrNoMemory);
    MemoryClear(dest, sizeof(my_destination_mgr));
    THROW_IF((dest->buffer = MemoryAllocate(OUTPUT_BUF_SIZE)) == NULL, kATErrNoMemory);
    dest->pub.next_output_byte = dest->buffer;
    dest->pub.free_in_buffer = OUTPUT_BUF_SIZE;
    dest->pub.init_destination = init_destination;
    dest->pub.empty_output_buffer = empty_output_buffer;
    dest->pub.term_destination = term_destination;
    dest->stream = stream;
    cinfo.dest = &dest->pub;

    cinfo.image_width = bounds.right - bounds.left;
    cinfo.image_height = bounds.bottom - bounds.top;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    if (bg != NULL) {
        jpeg_set_quality(&cinfo, (255U - bg->compression) * 100 / 255, TRUE);
        if (bg->gamma != 0.0)
            cinfo.input_gamma = bg->gamma;
    }
    jpeg_start_compress(&cinfo, TRUE);
    THROW_IF((scan = MemoryAllocate(cinfo.image_width * cinfo.input_components)) == NULL, kATErrNoMemory);
    for (y = 0; y < cinfo.image_height; y++) {
        for (x = 0; x < cinfo.image_width; x++) {
            DT_ImageGetRawColor(image, NULL, x, y, &color);
            scan[x * 3] = color.red;
            scan[x * 3 + 1] = color.green;
            scan[x * 3 + 2] = color.blue;
        }
        TRACE_IF(jpeg_write_scanlines(&cinfo, &scan, 1) == 0, kDTErrInternal);
    }
    jpeg_finish_compress(&cinfo);
done:
    jpeg_destroy_compress(&cinfo);
    if (locked)
        DT_ImageUnlock(image, NULL);
    if (scan != NULL)
        MemoryDeallocate(scan);
    if (dest != NULL) {
        if (dest->buffer != NULL)
            MemoryDeallocate(dest->buffer);
        MemoryDeallocate(dest);
    }
    return err;
}
