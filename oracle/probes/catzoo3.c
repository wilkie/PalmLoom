/*
 * 16 lists popped up in a pseudo-random order, seed 3: of a database's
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

    until = TimGetTicks() + 500;
    press("down", 500);
    press("down", 1200);
    press("down", 1900);
    ask(157, 32, 2700);
    ask(18, 146, 3400);
    ask(18, 146, 4000);
    ask(0, 1, 4600);
    pictureLater("0 up", 2400);
    named(15, 19824);
    chosen(0, 2031, 2011, 1, 1, 2, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 310;
    ask(22, 52, 800);
    ask(18, 146, 1500);
    ask(18, 146, 2100);
    ask(0, 158, 2700);
    pictureLater("1 up", 500);
    named(8, 9555);
    chosen(1, 2033, 2013, 1, dmAllCategories, 1, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 500;
    press("down", 500);
    press("up", 1200);
    press("up", 1700);
    ask(78, 79, 2700);
    ask(18, 146, 3400);
    ask(18, 146, 4000);
    ask(0, 158, 4600);
    pictureLater("2 up", 2400);
    named(14, 32040);
    chosen(2, 2035, 2015, 1, 8, 2, categoryHideEditCategory);
    until = TimGetTicks() + 190;
    ask(38, 17, 800);
    ask(0, 158, 1500);
    pictureLater("3 up", 500);
    items(3, 2010, 15, 6, 14, 5);
    until = TimGetTicks() + 190;
    ask(97, 66, 800);
    ask(0, 158, 1500);
    pictureLater("4 up", 500);
    items(4, 2014, 10, 10, 5, 2);
    until = TimGetTicks() + 380;
    press("up", 500);
    press("down", 1200);
    ask(18, 146, 2200);
    ask(18, 146, 2800);
    ask(0, 1, 3400);
    pictureLater("5 up", 1900);
    named(12, 10158);
    chosen(5, 2035, 2015, 1, 7, 0, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 120;
    ask(0, 1, 800);
    pictureLater("6 up", 500);
    items(6, 2012, 15, 3, 1, 5);
    until = TimGetTicks() + 220;
    press("down", 500);
    press("down", 1000);
    ask(0, 1, 1800);
    pictureLater("7 up", 1500);
    items(7, 2013, 28, 28, 25, 26);
    until = TimGetTicks() + 190;
    press("down", 500);
    ask(0, 158, 1500);
    pictureLater("8 up", 1200);
    items(8, 2011, 12, 12, 4, 6);
    until = TimGetTicks() + 290;
    press("down", 500);
    ask(18, 146, 1300);
    ask(18, 146, 1900);
    ask(0, 158, 2500);
    pictureLater("9 up", 1000);
    named(14, 18313);
    chosen(9, 2036, 2016, 1, 0, 2, categoryHideEditCategory);
    until = TimGetTicks() + 410;
    press("down", 500);
    press("down", 1000);
    ask(75, 112, 1800);
    ask(18, 146, 2500);
    ask(18, 146, 3100);
    ask(0, 1, 3700);
    pictureLater("10 up", 1500);
    named(2, 430);
    chosen(10, 2035, 2015, 1, 0, 2, categoryHideEditCategory);
    until = TimGetTicks() + 480;
    press("down", 500);
    press("down", 1000);
    press("down", 1500);
    ask(34, 52, 2500);
    ask(18, 146, 3200);
    ask(18, 146, 3800);
    ask(0, 1, 4400);
    pictureLater("11 up", 2200);
    named(16, 17518);
    chosen(11, 2033, 2013, 0, 0, 1, categoryHideEditCategory);
    until = TimGetTicks() + 190;
    ask(69, 136, 800);
    ask(0, 158, 1500);
    pictureLater("12 up", 500);
    items(12, 2010, 2, 2, 0, 0);
    until = TimGetTicks() + 240;
    ask(18, 146, 800);
    ask(18, 146, 1400);
    ask(0, 1, 2000);
    pictureLater("13 up", 500);
    named(2, 16888);
    chosen(13, 2032, 2012, 0, 0, 1, categoryDefaultEditCategoryString);
    until = TimGetTicks() + 330;
    press("down", 500);
    press("down", 1200);
    ask(63, 99, 2200);
    ask(0, 1, 2900);
    pictureLater("14 up", 1900);
    items(14, 2015, 19, 7, 11, 14);
    until = TimGetTicks() + 310;
    ask(108, 109, 800);
    ask(18, 146, 1500);
    ask(18, 146, 2100);
    ask(0, 158, 2700);
    pictureLater("15 up", 500);
    named(14, 15100);
    chosen(15, 2036, 2016, 1, 0, 2, categoryHideEditCategory);

    FrmEraseForm(form);
    FrmDeleteForm(form);
    MemHandleUnlock(h);
    DmCloseDatabase(db);
    DmDeleteDatabase(0, id);
    probeEnd();
    return 0;
}
