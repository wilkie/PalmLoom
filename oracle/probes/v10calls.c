/*
 * The calls as the first system had them, each the later one given what it
 * could not ask: CategoryCreateListV10, CategoryFreeListV10 and
 * CategorySelectV10 of Memo Pad's categories, SelectDayV10 and
 * SysKeyboardDialogV10; and MemHeapFreeByOwnerID, PwdRemove and WinModal.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

extern Err freeByOwner(UInt16 heapID, UInt16 ownerID) SYS_TRAP(0xA010);
extern void removePassword(void) SYS_TRAP(0xA29A);
extern Boolean modal(WinHandle window) SYS_TRAP(0xA227);

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void quiet(void)
{
    EventType e;

    do {
        EvtGetEvent(&e, 5);
        if (!SysHandleEvent(&e))
            FrmHandleEvent(FrmGetActiveForm(), &e);
    } while (e.eType != nilEvent);
}

static void listed(const Char *name, ListType *list)
{
    Int16 i, count = LstGetNumberOfItems(list);
    RectangleType r;
    FormType *form = FrmGetActiveForm();

    number("items", name, count);
    number("selection", name, LstGetSelection(list));
    FrmGetObjectBounds(form, FrmGetObjectIndex(form, 1702), &r);
    number("height", name, r.extent.y);
    for (i = 0; i < count; i++)
        probe("item", name, LstGetSelectionText(list, i));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    ListType *list;
    ControlType *trigger;
    DmOpenRef db;
    WinHandle window;
    RectangleType r;
    UInt16 category, error;
    Int16 month = 3, day = 17, year = 1998;
    static Char name[dmCategoryLength];
    MemPtr one, two, three;
    UInt32 before, after, most;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    one = MemPtrNew(100);
    two = MemPtrNew(200);
    three = MemPtrNew(300);
    number("MemPtrSetOwner", "one", MemPtrSetOwner(one, 9));
    number("MemPtrSetOwner", "three", MemPtrSetOwner(three, 9));
    MemHeapFreeBytes(0, &before, &most);
    number("MemHeapFreeByOwnerID", "", freeByOwner(0, 9));
    MemHeapFreeBytes(0, &after, &most);
    number("freed", "", after - before);
    number("two's size", "", MemPtrSize(two));
    MemPtrFree(two);

    pictureOpen();
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    quiet();
    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1702));
    trigger = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1701));
    db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadWrite);
    number("opened", "", db != 0);

    CategoryCreateListV10(db, list, 1, true);
    listed("all", list);
    CategoryFreeListV10(db, list);
    CategoryCreateListV10(db, list, 2, false);
    listed("not all", list);
    CategoryFreeListV10(db, list);

    category = 0;
    CategoryGetName(db, category, name);
    CategorySetTriggerLabel(trigger, name);
    probe("pen", "tap 100 20 after 1500", "200");
    pictureLater("select", 1000);
    number("CategorySelectV10", "", CategorySelectV10(db, form, 1701, 1702, true, &category, name));
    number("category", "", category);
    probe("name", "", name);
    probe("label", "", CtlGetLabel(trigger));
    picture("selected");
    quiet();

    probe("pen", "tap 60 90 after 1500", "200");
    pictureLater("day", 1000);
    number("SelectDayV10", "", SelectDayV10(&month, &day, &year, "Set Date"));
    number("month", "", month);
    number("day", "", day);
    number("year", "", year);
    picture("day chosen");
    quiet();

    FrmSetFocus(form, FrmGetObjectIndex(form, 1704));
    probe("pen", "tap 40 90 after 1500", "200");
    probe("pen", "tap 17 147 after 3000", "200");
    SysKeyboardDialogV10();
    probe("typed", "", FldGetTextPtr(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1704))));
    quiet();
    DmCloseDatabase(db);

    number("PwdExists", "none", PwdExists());
    PwdSet(0, "secret");
    number("PwdExists", "set", PwdExists());
    removePassword();
    number("PwdExists", "removed", PwdExists());
    removePassword();
    number("PwdExists", "removed again", PwdExists());

    number("WinModal", "the form", modal(FrmGetWindowHandle(form)));
    RctSetRectangle(&r, 20, 20, 60, 60);
    window = WinCreateWindow(&r, dialogFrame, true, false, &error);
    number("WinModal", "modal", modal(window));
    WinDeleteWindow(window, false);
    window = WinCreateWindow(&r, dialogFrame, false, true, &error);
    number("WinModal", "not", modal(window));
    WinDeleteWindow(window, false);
    probeEnd();
    return 0;
}
