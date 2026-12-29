/*
 * LstSetSelection of lists shown: a list of ten items, three shown, its
 * second selected; another in view, the same again, ones below and above
 * what shows, one near its end, one past its last, none, and one from
 * none. Then a list with room to spare, one its program draws, and one
 * erased. After each, the first item shown, the selection and a picture.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static ListType *list(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* An item drawn by the program: which, and where. */
static void draw(Int16 item, RectangleType *bounds, Char **texts)
{
    Char args[20], *p;

    probeNumber(args, item);
    p = probeNumber(probeResult, bounds->topLeft.x);
    *p++ = ' ';
    p = probeNumber(p, bounds->topLeft.y);
    *p++ = ' ';
    p = probeNumber(p, bounds->extent.x);
    *p++ = ' ';
    probeNumber(p, bounds->extent.y);
    probe("draw item", args, probeResult);
    WinDrawLine(bounds->topLeft.x, bounds->topLeft.y + item, bounds->topLeft.x + 10,
        bounds->topLeft.y + item);
}

static void select(const Char *name, UInt16 id, Int16 item)
{
    probeNote(name);
    LstSetSelection(list(id), item);
    number("top item", name, list(id)->topItem);
    number("LstGetSelection", name, LstGetSelection(list(id)));
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    LstSetSelection(list(2001), 1);
    LstSetSelection(list(2002), 0);
    LstSetSelection(list(2003), noListSelection);
    FrmDrawForm(form);
    picture("drawn");
    select("in view", 2001, 2);
    select("the same", 2001, 2);
    select("below", 2001, 5);
    select("above", 2001, 3);
    select("near the end", 2001, 8);
    select("in view at the end", 2001, 9);
    select("first", 2001, 0);
    LstScrollList(list(2001), winDown, 4);
    select("the same out of view", 2001, 0);
    select("past the last", 2001, 12);
    select("none", 2001, noListSelection);
    select("none again", 2001, noListSelection);
    select("from none", 2001, 1);
    select("room to spare", 2002, 1);
    LstSetDrawFunction(list(2003), draw);
    select("own in view", 2003, 1);
    select("own below", 2003, 6);
    LstEraseList(list(2001));
    select("erased", 2001, 7);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
