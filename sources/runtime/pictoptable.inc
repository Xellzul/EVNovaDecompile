/* the opcodes below 0xa2 (Inside Macintosh: Imaging With QuickDraw, A-22) */
static PictOpcode gDT_PictOpTable[kPictLastTableOp + 1] = {
    PICT_OP(0, NULL, "nop"),                                /* 0x00 */
    PICT_OP(kOpWordSize, NULL, "clipRgn"),                  /* 0x01 */
    PICT_OP(8, NULL, "bkPat"),                              /* 0x02 */
    PICT_OP(2, NULL, "txFont"),                             /* 0x03 */
    PICT_OP(1, NULL, "txFace"),                             /* 0x04 */
    PICT_OP(2, NULL, "txMode"),                             /* 0x05 */
    PICT_OP(4, NULL, "spExtra"),                            /* 0x06 */
    PICT_OP(4, NULL, "pnSize"),                             /* 0x07 */
    PICT_OP(2, NULL, "pnMode"),                             /* 0x08 */
    PICT_OP(8, NULL, "pnPat"),                              /* 0x09 */
    PICT_OP(8, NULL, "thePat"),                             /* 0x0a */
    PICT_OP(4, NULL, "ovSize"),                             /* 0x0b */
    PICT_OP(4, NULL, "origin"),                             /* 0x0c */
    PICT_OP(2, NULL, "txSize"),                             /* 0x0d */
    PICT_OP(4, NULL, "fgColor"),                            /* 0x0e */
    PICT_OP(4, NULL, "bgColor"),                            /* 0x0f */
    PICT_OP(8, NULL, "txRatio"),                            /* 0x10 */
    PICT_OP(1, NULL, "versionOp"),                          /* 0x11 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat, "bkPixPat"),      /* 0x12 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat, "pnPixPat"),      /* 0x13 */
    PICT_OP(kOpHandler, _PICT_SkipPixPat, "fillPixPat"),    /* 0x14 */
    PICT_OP(2, NULL, "pnLocHFrac"),                         /* 0x15 */
    PICT_OP(2, NULL, "chExtra"),                            /* 0x16 */
    PICT_OP(0, NULL, "reserved"),                           /* 0x17 */
    PICT_OP(0, NULL, "reserved"),
    PICT_OP(0, NULL, "reserved"),
    PICT_OP(6, NULL, "rgbFgColor"),                         /* 0x1a */
    PICT_OP(6, NULL, "rgbBgColor"),                         /* 0x1b */
    PICT_OP(0, NULL, "hiliteMode"),                         /* 0x1c */
    PICT_OP(6, NULL, "hiliteColor"),                        /* 0x1d */
    PICT_OP(0, NULL, "defHilite"),                          /* 0x1e */
    PICT_OP(6, NULL, "opColor"),                            /* 0x1f */
    PICT_DRAW_OP(8, "line"),                                /* 0x20 */
    PICT_DRAW_OP(4, "lineFrom"),                            /* 0x21 */
    PICT_DRAW_OP(6, "shortLine"),                           /* 0x22 */
    PICT_DRAW_OP(2, "shortLineFrom"),                       /* 0x23 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),                /* 0x24 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(kOpLongText, "longText"),                  /* 0x28 */
    PICT_DRAW_OP(kOpDHText, "dhText"),                      /* 0x29 */
    PICT_DRAW_OP(kOpDHText, "dvText"),                      /* 0x2a */
    PICT_DRAW_OP(kOpDHDVText, "dhdvText"),                  /* 0x2b */
    PICT_OP(kOpLongText, NULL, "fontName"),                 /* 0x2c */
    PICT_OP(10, NULL, "lineJustify"),                       /* 0x2d */
    PICT_OP(8, NULL, "glyphState"),                         /* 0x2e */
    PICT_OP(kOpWordLength, NULL, "reserved"),               /* 0x2f */
    PICT_DRAW_OP(8, "frameRect"),                           /* 0x30 */
    PICT_DRAW_OP(8, "paintRect"),                           /* 0x31 */
    PICT_OP(8, NULL, "eraseRect"),                          /* 0x32 */
    PICT_DRAW_OP(8, "invertRect"),                          /* 0x33 */
    PICT_DRAW_OP(8, "fillRect"),                            /* 0x34 */
    PICT_DRAW_OP(8, "reserved"),                            /* 0x35 */
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(0, "frameSameRect"),                       /* 0x38 */
    PICT_DRAW_OP(0, "paintSameRect"),                       /* 0x39 */
    PICT_DRAW_OP(0, "eraseSameRect"),                       /* 0x3a */
    PICT_DRAW_OP(0, "invertSameRect"),                      /* 0x3b */
    PICT_DRAW_OP(0, "fillSameRect"),                        /* 0x3c */
    PICT_DRAW_OP(0, "reserved"),                            /* 0x3d */
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(8, "frameRRect"),                          /* 0x40 */
    PICT_DRAW_OP(8, "paintRRect"),                          /* 0x41 */
    PICT_DRAW_OP(8, "eraseRRect"),                          /* 0x42 */
    PICT_DRAW_OP(8, "invertRRect"),                         /* 0x43 */
    PICT_DRAW_OP(8, "fillRRect"),                           /* 0x44 */
    PICT_DRAW_OP(8, "reserved"),                            /* 0x45 */
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(0, "frameSameRRect"),                      /* 0x48 */
    PICT_DRAW_OP(0, "paintSameRRect"),                      /* 0x49 */
    PICT_DRAW_OP(0, "eraseSameRRect"),                      /* 0x4a */
    PICT_DRAW_OP(0, "invertSameRRect"),                     /* 0x4b */
    PICT_DRAW_OP(0, "fillSameRRect"),                       /* 0x4c */
    PICT_DRAW_OP(0, "reserved"),                            /* 0x4d */
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(8, "frameOval"),                           /* 0x50 */
    PICT_DRAW_OP(8, "paintOval"),                           /* 0x51 */
    PICT_DRAW_OP(8, "eraseOval"),                           /* 0x52 */
    PICT_DRAW_OP(8, "invertOval"),                          /* 0x53 */
    PICT_DRAW_OP(8, "fillOval"),                            /* 0x54 */
    PICT_DRAW_OP(8, "reserved"),                            /* 0x55 */
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(8, "reserved"),
    PICT_DRAW_OP(0, "frameSameOval"),                       /* 0x58 */
    PICT_DRAW_OP(0, "paintSameOval"),                       /* 0x59 */
    PICT_DRAW_OP(0, "eraseSameOval"),                       /* 0x5a */
    PICT_DRAW_OP(0, "invertSameOval"),                      /* 0x5b */
    PICT_DRAW_OP(0, "fillSameOval"),                        /* 0x5c */
    PICT_DRAW_OP(0, "reserved"),                            /* 0x5d */
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(12, "frameArc"),                           /* 0x60 */
    PICT_DRAW_OP(12, "paintArc"),                           /* 0x61 */
    PICT_DRAW_OP(12, "eraseArc"),                           /* 0x62 */
    PICT_DRAW_OP(12, "invertArc"),                          /* 0x63 */
    PICT_DRAW_OP(12, "fillArc"),                            /* 0x64 */
    PICT_DRAW_OP(12, "reserved"),                           /* 0x65 */
    PICT_DRAW_OP(12, "reserved"),
    PICT_DRAW_OP(12, "reserved"),
    PICT_DRAW_OP(4, "frameSameArc"),                        /* 0x68 */
    PICT_DRAW_OP(4, "paintSameArc"),                        /* 0x69 */
    PICT_DRAW_OP(4, "eraseSameArc"),                        /* 0x6a */
    PICT_DRAW_OP(4, "invertSameArc"),                       /* 0x6b */
    PICT_DRAW_OP(4, "fillSameArc"),                         /* 0x6c */
    PICT_DRAW_OP(4, "reserved"),                            /* 0x6d */
    PICT_DRAW_OP(4, "reserved"),
    PICT_DRAW_OP(4, "reserved"),
    PICT_DRAW_OP(kOpWordSize, "framePoly"),                 /* 0x70 */
    PICT_DRAW_OP(kOpWordSize, "paintPoly"),                 /* 0x71 */
    PICT_DRAW_OP(kOpWordSize, "erasePoly"),                 /* 0x72 */
    PICT_DRAW_OP(kOpWordSize, "invertPoly"),                /* 0x73 */
    PICT_DRAW_OP(kOpWordSize, "fillPoly"),                  /* 0x74 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),                /* 0x75 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(0, "frameSamePoly"),                       /* 0x78 */
    PICT_DRAW_OP(0, "paintSamePoly"),                       /* 0x79 */
    PICT_DRAW_OP(0, "eraseSamePoly"),                       /* 0x7a */
    PICT_DRAW_OP(0, "invertSamePoly"),                      /* 0x7b */
    PICT_DRAW_OP(0, "fillSamePoly"),                        /* 0x7c */
    PICT_DRAW_OP(0, "reserved"),                            /* 0x7d */
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(kOpWordSize, "frameRgn"),                  /* 0x80 */
    PICT_DRAW_OP(kOpWordSize, "paintRgn"),                  /* 0x81 */
    PICT_DRAW_OP(kOpWordSize, "eraseRgn"),                  /* 0x82 */
    PICT_DRAW_OP(kOpWordSize, "invertRgn"),                 /* 0x83 */
    PICT_DRAW_OP(kOpWordSize, "fillRgn"),                   /* 0x84 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),                /* 0x85 */
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(kOpWordLength, "reserved"),
    PICT_DRAW_OP(0, "frameSameRgn"),                        /* 0x88 */
    PICT_DRAW_OP(0, "paintSameRgn"),                        /* 0x89 */
    PICT_DRAW_OP(0, "eraseSameRgn"),                        /* 0x8a */
    PICT_DRAW_OP(0, "invertSameRgn"),                       /* 0x8b */
    PICT_DRAW_OP(0, "fillSameRgn"),                         /* 0x8c */
    PICT_DRAW_OP(0, "reserved"),                            /* 0x8d */
    PICT_DRAW_OP(0, "reserved"),
    PICT_DRAW_OP(0, "reserved"),
    PICT_OP(kOpHandler, _PICT_HandleBits, "bitsRect"),      /* 0x90 */
    PICT_OP(kOpHandler, _PICT_HandleBits, "bitsRgn"),       /* 0x91 */
    PICT_OP(kOpWordLength, NULL, "reserved"),               /* 0x92 */
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpHandler, _PICT_HandleBits, "packBitsRect"),  /* 0x98 */
    PICT_OP(kOpHandler, _PICT_HandleBits, "packBitsRgn"),   /* 0x99 */
    PICT_OP(kOpHandler, _PICT_HandleBits, "directBitsRect"),/* 0x9a */
    PICT_OP(kOpHandler, _PICT_HandleBits, "directBitsRgn"), /* 0x9b */
    PICT_OP(kOpWordLength, NULL, "reserved"),               /* 0x9c */
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(kOpWordLength, NULL, "reserved"),
    PICT_OP(2, NULL, "shortComment"),                       /* 0xa0 */
    PICT_OP(kOpLongComment, NULL, "longComment")            /* 0xa1 */
};
