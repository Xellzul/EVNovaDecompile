/* whether two RLE frames touch, or a frame and a point */
#include "spriteworld.h"

// i386 0x000c0c8d ppc 0x000cca58
Boolean BlitPixieRLECollision(
    unsigned char *srcTokens,
    unsigned char *dstTokens,
    Rect *srcRect,
    Rect *dstRect)
{
    unsigned long   token1,op1,count1;
    unsigned long   token2,op2,count2;
    unsigned char   *nextRow1,*nextRow2;
    long            x,width;
    long            y,height;
    long            x1,x2;
    int             solid1,solid2;

        // advance source to first row
    for ( y = 0; y < srcRect->top; y++ )
    {
        token1 = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op1 = token1 >> kTokenShift;
        count1 = token1 & kCountMask;

        if ( op1 == kLineStartToken )
            srcTokens += count1;
        else if ( op1 == kEndShapeToken )
            return false;
    }

        // advance dest to first row
    for ( y = 0; y < dstRect->top; y++ )
    {
        token2 = *((TokenDataType *) dstTokens);
        dstTokens += sizeof(TokenDataType);

        op2 = token2 >> kTokenShift;
        count2 = token2 & kCountMask;

        if ( op2 == kLineStartToken )
            dstTokens += count2;
        else if ( op2 == kEndShapeToken )
            return false;
    }

    height = srcRect->bottom - srcRect->top;
    width = srcRect->right - srcRect->left;

        // check the intersecting rows for span overlap
    for ( y = 0; y < height; y++ )
    {
        token1 = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);

        op1 = token1 >> kTokenShift;
        count1 = token1 & kCountMask;

        token2 = *((TokenDataType *) dstTokens);
        dstTokens += sizeof(TokenDataType);

        op2 = token2 >> kTokenShift;
        count2 = token2 & kCountMask;

        if ( op1 == kEndShapeToken || op2 == kEndShapeToken )
            return false;

        if ( op1 != kLineStartToken || op2 != kLineStartToken )
			;	/* checked, and passed over */

        nextRow1 = srcTokens + count1;
        nextRow2 = dstTokens + count2;

        op1 = -1;
        op2 = -1;
        solid1 = false;
        solid2 = false;
        x1 = - srcRect->left;
        x2 = - dstRect->left;

        for ( x = x1 < x2 ? x1 : x2 ; x < width; x = x1 < x2 ? x1 : x2  )
        {
            if ( x1 < x2 )
            {
                token1 = *((TokenDataType *) srcTokens);
                srcTokens += sizeof(TokenDataType);

                op1 = token1 >> kTokenShift;
                count1 = token1 & kCountMask;

                switch ( op1 )
                {
                    case kDrawPixelsToken:
                        solid1 = true;
                        x1 += count1;
                        srcTokens += count1;
                        PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
                        break;
                    case kSkipPixelsToken:
                        solid1 = false;
                        x1 += count1;
                        break;
                    case kLineStartToken:
                        solid1 = false;
                        x1 = width;
                        break;
                    case kEndShapeToken:
                        return false;
                }
            }
            else
            {
                token2 = *((TokenDataType *) dstTokens);
                dstTokens += sizeof(TokenDataType);

                op2 = token2 >> kTokenShift;
                count2 = token2 & kCountMask;

                switch ( op2 )
                {
                    case kDrawPixelsToken:
                        solid2 = true;
                        x2 += count2;
                        dstTokens += count2;
                        PtrAddBytes(dstTokens, ALIGN_PTR(dstTokens));
                        break;
                    case kSkipPixelsToken:
                        solid2 = false;
                        x2 += count2;
                        break;
                    case kLineStartToken:
                        solid2 = false;
                        x2 = width;
                        break;
                    case kEndShapeToken:
                        return false;
                }
            }

            if ( solid1 && solid2 )
                return true;

            if ( op1 == kLineStartToken || op2 == kLineStartToken )
                break;
        }

        srcTokens = nextRow1;
        dstTokens = nextRow2;
    }

    return false;
}

/* whether an RLE frame covers a point */
// i386 0x000c0ebf ppc 0x000ccd04
Boolean BlitPixieRLECollisionWithPoint(unsigned char *srcTokens, Point *testPoint, Rect *srcRect)
{
    unsigned long token;
    unsigned long op;
    unsigned long count;
    long runStart;
    long y;
    long x;
    unsigned char *nextRow;

    for (y = 0; y < testPoint->v - srcRect->top; y++) {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);
        op = token >> kTokenShift;
        count = token & kCountMask;

        if (op == kLineStartToken)
            srcTokens += count;
        else if (op == kEndShapeToken)
            return false;
    }

    token = *((TokenDataType *) srcTokens);
    srcTokens += sizeof(TokenDataType);
    op = token >> kTokenShift;
    count = token & kCountMask;

    if (op == kEndShapeToken)
        return false;

    nextRow = srcTokens + count;

    op = -1;
    runStart = x = srcRect->left;

    while (op != kLineStartToken && op != kEndShapeToken) {
        token = *((TokenDataType *) srcTokens);
        srcTokens += sizeof(TokenDataType);
        op = token >> kTokenShift;
        count = token & kCountMask;

        switch (op) {
        case kDrawPixelsToken:
            x += count;
            /* BUG: runStart stays behind drawn runs, so the gaps after them count too, and x is one past the run */
            if (testPoint->h >= runStart && testPoint->h <= x)
                return true;

            srcTokens += count;
            PtrAddBytes(srcTokens, ALIGN_PTR(srcTokens));
            break;

        case kSkipPixelsToken:
            runStart += count;
            x += count;
            break;

        case kLineStartToken:
            runStart = x = srcRect->left;
            break;

        case kEndShapeToken:
            return false;
        }
    }

    return false;
}
