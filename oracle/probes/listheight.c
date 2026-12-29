/*
 * A list of twenty items given heights by LstSetHeight from one line to
 * more than the screen has, from three places and scrolled three ways, in
 * two fonts: its bounds, first item and selection. And a list made by
 * CategoryCreateList of a database with few categories and with all, at
 * three places, sized to them or not, All and those not editable shown or
 * not, and each kind of category current.
 */

#include "probe.h"

static FormType *form;

static void say(const Char *function, const Char *args, ListType *list)
{
    Char *p = probeNumber(probeResult, list->bounds.topLeft.y);

    *p++ = ' ';
    p = probeNumber(p, list->bounds.extent.y);
    *p++ = ' ';
    p = probeNumber(p, list->topItem);
    *p++ = ' ';
    p = probeNumber(p, list->currentItem);
    *p++ = ' ';
    p = probeNumber(p, list->numItems);
    *p = 0;
    probe(function, args, probeResult);
}

static Char *next(Char *p, Int32 value)
{
    if (p[0])
        p += StrLen(p);
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void heights(ListType *list)
{
    static const Int16 rows[] = { 0, 1, 4, 10, 13, 14, 15, 20, 30, -1 };
    static const Int16 tops[] = { 0, 40, 130 };
    static const Int16 firsts[] = { 0, 9, 19 };
    UInt16 r, t, f, font;
    Char args[60], *p;

    for (font = 0; font < 2; font++)
        for (t = 0; t < 3; t++)
            for (f = 0; f < 3; f++)
                for (r = 0; r < 10; r++) {
                    if (font && f != 1)
                        continue;
                    list->font = font ? largeFont : stdFont;
                    list->bounds.topLeft.y = tops[t];
                    list->bounds.extent.y = 44;
                    list->topItem = firsts[f];
                    LstSetHeight(list, rows[r]);
                    args[0] = 0;
                    p = next(args, font);
                    p = next(p, tops[t]);
                    p = next(p, firsts[f]);
                    next(p, rows[r]);
                    say("LstSetHeight", args, list);
                }
    list->font = stdFont;
}

static void categories(DmOpenRef db, ListType *list, const Char *name)
{
    static const UInt16 currents[] = { 0, 1, 2, 9, 15, 255 };
    static const Int16 tops[] = { 20, 100 };
    UInt16 c, t, flags;
    Char args[60], *p;

    for (t = 0; t < 2; t++)
        for (flags = 0; flags < 8; flags++)
            for (c = 0; c < 6; c++) {
                if (t && c > 1)
                    continue;
                list->bounds.topLeft.y = tops[t];
                list->bounds.extent.y = 33;
                list->topItem = 0;
                CategoryCreateList(db, list, currents[c], flags & 1, flags & 2, 2,
                    flags & 4 ? categoryDefaultEditCategoryString : categoryHideEditCategory,
                    c != 4);
                StrCopy(args, name);
                p = args + StrLen(args);
                *p++ = ' ';
                *p = 0;
                p = next(p, tops[t]);
                p = next(p, flags);
                next(p, currents[c]);
                say("CategoryCreateList", args, list);
                CategoryFreeList(db, list, flags & 1,
                    flags & 4 ? categoryDefaultEditCategoryString : categoryHideEditCategory);
            }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    DmOpenRef db;
    LocalID id, info;
    MemHandle h;
    AppInfoType fill, *at;
    UInt16 i;
    ListType *list;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(3950);
    heights(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3951)));
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3952));
    DmCreateDatabase(0, "Listed", 'pLlh', 'DATA', false);
    id = DmFindDatabase(0, "Listed");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewHandle(db, sizeof(AppInfoType));
    at = MemHandleLock(h);
    MemSet(&fill, sizeof fill, 0);
    StrCopy(fill.categoryLabels[0], "Unfiled");
    StrCopy(fill.categoryLabels[1], "Fixed");
    StrCopy(fill.categoryLabels[9], "Ninth");
    DmWrite(at, 0, &fill, sizeof fill);
    info = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &info, NULL, NULL, NULL);
    categories(db, list, "few");
    for (i = 2; i < 16; i++) {
        StrCopy(fill.categoryLabels[i], "Name ");
        StrIToA(fill.categoryLabels[i] + 5, (i * 7) % 16);
    }
    DmWrite(at, 0, &fill, sizeof fill);
    categories(db, list, "all");
    MemHandleUnlock(h);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
