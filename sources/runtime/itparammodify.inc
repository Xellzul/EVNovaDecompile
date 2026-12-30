/* the body of _IT_ParamModify, whose head has two forms */
#line 1676 "it_item.c"
{
#if NOVA_VER <= 10008
    WindowNode *window = windowRef;
#endif
    int32_t err = 0;
    ITElement *tree = 0;
    ITInsert **link = 0;
    ITElement *child = 0;
    ITElement *element = 0;
    ITElement *after = 0;
    ITInsert *insert = 0;
    ITInsert *p;
    void **text = 0;
    void *saved = 0;
    ITRect clip = {0, 0, 0, 0};

#if NOVA_VER <= 10008
    ASSERT(windowRef != 0);
#else
    ASSERT(window != 0);
#endif

#line 1696 "it_item.c"
    ASSERT_STATE(gIT_Open);

    ASSERT_STATE(window->controls != 0);
    for (insert = window->controls->inserts; insert != 0 && index--; insert = insert->next)
        ;
#line 1704 "it_item.c"
    THROW_IF(insert == 0, kATErrNotFound);
#line 1708 "it_item.c"
    THROW_IF((saved = DT_GetClipRegion(window->image)) == 0, kATErrNoMemory);
    THROW_ERR(DT_SetClipRect(window->image, &clip));
    after = insert->element->next != 0 ? insert->element->next
                                       : PT_ParseTreeGetNext(window->source.root, insert->element);
    p = window->controls->inserts;
    while (p != 0) {
        if (!(p->element->order <= insert->element->order || (after != 0 && p->element->order >= after->order))) {
            _IT_ParamDispose(window, window->controls, p);
            p = 0;
        }
        p = p != 0 ? p->next : window->controls->inserts;
    }
    while (insert->element->child != 0)
        PT_ParseTreeRemove(window->source.root, insert->element->child, 1, 1);
#if NOVA_VER <= 10008
    if (value != 0 && *value != 0) {
#else
    if (value != 0) {
#endif
#ifdef IT_UNICODE
        if (wide && window->source.root->wide) {
            THROW_IF((text = IndirectInitialize(value, UnicodeGetByteCount((unsigned short *)value))) == 0, kATErrNoMemory);
            THROW_ERR(IndirectInsertUnicodeTag(text));
        } else if (wide) {
            ULong length;

            length = UnicodeGetCharCount((unsigned short *)value) + 1;
            THROW_IF((text = IndirectAllocate(length)) == 0, kATErrNoMemory);
            U2CStringCopySafe(*text, (unsigned short *)value, length, -1);
            THROW_ERR(IndirectSetSize(text, length - 1));
        } else
#endif
        {
#line 1732 "it_item.c"
            THROW_IF((text = IndirectInitialize(value, StringGetLength(value))) == 0, kATErrNoMemory);
        }
        THROW_ERR(PT_ParseTreeLoad(text, "SCRIPT", "LI BR P", 0, &tree));
        for (element = tree->child; element != 0; element = PT_ParseTreeGetNext(tree, element)) {
            if (element->name != 0 && NodeIsTag(element)) {
#ifdef IT_UNICODE
                if (element->wide) {
                    if (UnicodeCompare(kParameterW, (unsigned short *)element->name) != 0
                        && UnicodeCompare(kParamW, (unsigned short *)element->name) != 0)
                        continue;
                } else
#endif
                if (StringCompare("PARAMETER", element->name) != 0 && StringCompare("PARAM", element->name) != 0)
                    continue;
#line 1746 "it_item.c"
                THROW_ERR(_IT_ParamCreate(window, window->controls, element));
            }
        }
        PT_ParseTreeInsertNode(window->source.root, insert->element, tree, 1);
        tree = 0;
    }
#line 1761 "it_item.c"
    THROW_ERR(DT_SetClipRegion(window->image, saved));
    DT_RegionDispose(saved);
    saved = 0;


    THROW_ERR(_IT_ViewValidate(window));
done:
    if (tree != 0)
        PT_ParseTreeDispose(tree);
    if (text != 0) {
        IndirectDeallocate(text);
        text = 0;
    }
    if (saved != 0) {
        DT_SetClipRegion(window->image, saved);
        DT_RegionDispose(saved);
    }
    return err;
}
