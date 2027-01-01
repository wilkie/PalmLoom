/*
 * 16 lists popped up in a pseudo-random order, seed 1: of a database's
 * categories, by CategorySelect and as Palm OS 1 had it, few or all of them
 * named, any current; and of 1 to 30 items by LstPopupList, as tall as may
 * be; each at one of eight places, paged by the scroll buttons, tapped on
 * and off. While each is up, and after, the screen by hash (picture.h);
 * after, what was chosen, and the list's place, height, first item and
 * selection.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;
static DmOpenRef db;
static AppInfoType *info;
static Char texts[30][12];
static Char *choices[30];
static UInt32 until;

static Char *put(Char *p, Int32 n)
{
    p = probeNumber(p, n);
    *p++ = ' ';
    *p = 0;
    return p;
}

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void ask(Int16 x, Int16 y, UInt16 after)
{
    Char args[40];

    StrPrintF(args, "tap %d %d after %d", x, y, after);
    probe("pen", args, "100");
}

static __attribute__((unused)) void press(const Char *which, UInt16 after)
{
    Char args[40];

    StrPrintF(args, "press %s after %d", which, after);
    probe("button", args, "100");
}

static void drained(void)
{
    EventType e;

    do
        EvtGetEvent(&e, 5);
    while (e.eType != nilEvent || TimGetTicks() < until);
}

static void told(UInt16 n, Char *p, UInt16 id)
{
    ListType *list = object(id);
    Char name[12];

    p = put(p, list->bounds.topLeft.x);
    p = put(p, list->bounds.topLeft.y);
    p = put(p, list->bounds.extent.y);
    p = put(p, list->topItem);
    put(p, list->currentItem);
    StrIToA(name, n);
    probe("list", name, probeResult);
    drained();
    picture(name);
}

/* So many categories named, some short and some long, the rest not. */
static __attribute__((unused)) void named(UInt16 count, UInt16 mix)
{
    AppInfoType fill;
    UInt16 i;

    MemSet(&fill, sizeof fill, 0);
    StrCopy(fill.categoryLabels[0], "Unfiled");
    for (i = 1; i < count; i++) {
        StrIToA(fill.categoryLabels[i], (Int32)(i * 7 + mix) % 23);
        if ((mix >> i) & 1)
            StrCat(fill.categoryLabels[i], " and more");
        fill.categoryUniqIDs[i] = (UInt8)i;
    }
    DmWrite(info, 0, &fill, sizeof fill);
}

static __attribute__((unused)) void chosen(UInt16 n, UInt16 control, UInt16 list, Boolean title, UInt16 current, UInt8 uneditable, UInt32 editing)
{
    Char label[32], *p;
    Boolean edited;

    StrCopy(label, "Was");
    edited = CategorySelect(db, form, control, list, title, &current, label, uneditable, editing);
    p = put(put(probeResult, edited), current);
    StrCopy(p, label);
    p += StrLen(p);
    *p++ = ' ';
    told(n, p, list);
}

static __attribute__((unused)) void chosenV10(UInt16 n, UInt16 control, UInt16 list, Boolean title, UInt16 current)
{
    Char label[32], *p;
    Boolean edited;

    StrCopy(label, "Was");
    edited = CategorySelectV10(db, form, control, list, title, &current, label);
    p = put(put(probeResult, edited), current);
    StrCopy(p, label);
    p += StrLen(p);
    *p++ = ' ';
    told(n, p, list);
}

static __attribute__((unused)) void items(UInt16 n, UInt16 id, UInt16 count, UInt16 rows, UInt16 selection, UInt16 top)
{
    ListType *list = object(id);

    LstSetListChoices(list, choices, count);
    LstSetHeight(list, rows);
    LstSetSelection(list, selection);
    LstSetTopItem(list, top);
    told(n, put(probeResult, LstPopupList(list)), id);
    LstSetListChoices(list, NULL, 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID id, local;
    MemHandle h;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    for (i = 0; i < 30; i++) {
        StrIToA(texts[i], i + 1);
        if (i % 3)
            StrCat(texts[i], i % 3 == 1 ? " item" : " longer");
        choices[i] = texts[i];
    }
    DmCreateDatabase(0, "Listed", 'pLcz', 'DATA', false);
    id = DmFindDatabase(0, "Listed");
    db = DmOpenDatabase(0, id, dmModeReadWrite);
    h = DmNewHandle(db, sizeof(AppInfoType));
    info = MemHandleLock(h);
    local = MemHandleToLocalID(h);
    DmSetDatabaseInfo(0, id, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &local, NULL, NULL, NULL);
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    until = TimGetTicks() + 330;
    press("up", 500);
    press("down", 1200);
    ask(90, 135, 2200);
    ask(0, 158, 2900);
    pictureLater("0 up", 1900);
    items(0, 2016, 12, 8, 0, 7);
    until = TimGetTicks() + 290;
    press("down", 500);
    ask(18, 146, 1300);
    ask(18, 146, 1900);
    ask(0, 1, 2500);
    pictureLater("1 up", 1000);
    named(14, 17682);
    chosenV10(1, 2030, 2010, 1, 7);
    until = TimGetTicks() + 310;
    ask(101, 35, 800);
    ask(18, 146, 1500);
    ask(18, 146, 2100);
    ask(0, 1, 2700);
    pictureLater("2 up", 500);
    named(16, 13962);
    chosenV10(2, 2037, 2017, 0, 1);
    until = TimGetTicks() + 360;
    press("down", 500);
    press("up", 1000);
    press("down", 1700);
    ask(115, 151, 2500);
    ask(0, 1, 3200);
    pictureLater("3 up", 2200);
    items(3, 2016, 28, 2, 25, 27);
    until = TimGetTicks() + 310;
    ask(140, 73, 800);
    ask(18, 146, 1500);
    ask(18, 146, 2100);
    ask(0, 1, 2700);
    pictureLater("4 up", 500);
    named(2, 8802);
    chosen(4, 2034, 2014, 0, 3, 1, categoryHideEditCategory);
    until = TimGetTicks() + 380;
    press("up", 500);
    ask(118, 129, 1500);
    ask(18, 146, 2200);
    ask(18, 146, 2800);
    ask(0, 158, 3400);
    pictureLater("5 up", 1200);
    named(8, 3741);
    chosen(5, 2032, 2012, 1, 4, 1, categoryHideEditCategory);
    until = TimGetTicks() + 360;
    press("up", 500);
    press("up", 1000);
    ask(18, 146, 2000);
    ask(18, 146, 2600);
    ask(159, 1, 3200);
    pictureLater("6 up", 1700);
    named(2, 7385);
    chosenV10(6, 2033, 2013, 0, 0);
    until = TimGetTicks() + 360;
    press("up", 500);
    press("up", 1000);
    press("down", 1700);
    ask(118, 111, 2500);
    ask(0, 1, 3200);
    pictureLater("7 up", 2200);
    items(7, 2012, 24, 5, 6, 1);
    until = TimGetTicks() + 430;
    press("down", 500);
    press("down", 1000);
    ask(94, 153, 2000);
    ask(18, 146, 2700);
    ask(18, 146, 3300);
    ask(0, 1, 3900);
    pictureLater("8 up", 1700);
    named(2, 31529);
    chosen(8, 2034, 2014, 0, dmAllCategories, 1, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 480;
    press("up", 500);
    press("down", 1000);
    press("up", 1500);
    ask(70, 104, 2500);
    ask(18, 146, 3200);
    ask(18, 146, 3800);
    ask(0, 158, 4400);
    pictureLater("9 up", 2200);
    named(5, 592);
    chosen(9, 2035, 2015, 0, 5, 2, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 240;
    press("up", 500);
    press("down", 1000);
    ask(0, 158, 2000);
    pictureLater("10 up", 1700);
    items(10, 2015, 25, 5, 2, 23);
    until = TimGetTicks() + 360;
    press("down", 500);
    ask(33, 96, 1300);
    ask(18, 146, 2000);
    ask(18, 146, 2600);
    ask(0, 158, 3200);
    pictureLater("11 up", 1000);
    named(3, 11150);
    chosen(11, 2030, 2010, 1, 0, 2, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 190;
    ask(125, 39, 800);
    ask(0, 1, 1500);
    pictureLater("12 up", 500);
    items(12, 2012, 11, 2, 9, 6);
    until = TimGetTicks() + 240;
    press("up", 500);
    ask(101, 146, 1300);
    ask(0, 1, 2000);
    pictureLater("13 up", 1000);
    items(13, 2011, 15, 2, 12, 0);
    until = TimGetTicks() + 240;
    ask(18, 146, 800);
    ask(18, 146, 1400);
    ask(0, 1, 2000);
    pictureLater("14 up", 500);
    named(1, 6157);
    chosen(14, 2034, 2014, 1, 0, 0, categoryHideEditCategory);
    until = TimGetTicks() + 240;
    ask(18, 146, 800);
    ask(18, 146, 1400);
    ask(0, 158, 2000);
    pictureLater("15 up", 500);
    named(3, 18029);
    chosen(15, 2032, 2012, 0, 2, 1, categoryHideEditCategory);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    MemHandleUnlock(h);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
