/* CenterPict's body: engineutils.c has the function at two places, by version */
{
    Rect r;
    Rect frame;

    if (pict != 0) {
        r = *bounds;
        QDGetPictureBounds(pict, &frame);
        bounds->top = (r.bottom - r.top - (frame.bottom - frame.top)) / 2 + r.top;
        bounds->bottom = frame.bottom - frame.top + bounds->top;
        bounds->left = (r.right - r.left - (frame.right - frame.left)) / 2 + r.left;
        bounds->right = frame.right - frame.left + bounds->left;
    }
}
