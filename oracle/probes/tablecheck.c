/*
 * The font a table's custom items are drawn with after a check box, as
 * Mass Transit's: a table of a check box and a custom item in each of
 * three rows, its routine recording the font and drawing a name. Marked
 * invalid and redrawn before its form is drawn, with the standard font
 * set, as Mass Transit does; then the form drawn; each call's font, the
 * font after each, and the screen.
 */

#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static const Char *phase;

static void drawItem(void *table, Int16 row, Int16 column, RectangleType *r)
{
    Char args[32];

    StrPrintF(args, "%s, row %d", phase, row);
    number("font", args, FntGetFont());
    WinDrawChars("Palm III", 8, r->topLeft.x, r->topLeft.y);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    TableType *t;
    Int16 row;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    t = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2));
    for (row = 0; row < 3; row++) {
        TblSetItemStyle(t, row, 0, checkboxTableItem);
        TblSetItemStyle(t, row, 1, customTableItem);
        TblSetItemInt(t, row, 0, 0);
        TblSetRowUsable(t, row, true);
    }
    TblSetColumnUsable(t, 0, true);
    TblSetColumnUsable(t, 1, true);
    TblSetCustomDrawProcedure(t, 1, drawItem);
    FntSetFont(stdFont);
    phase = "redrawn";
    TblMarkTableInvalid(t);
    TblRedrawTable(t);
    number("font", "after the redraw", FntGetFont());
    phase = "the form";
    FrmDrawForm(form);
    number("font", "after the form", FntGetFont());
    picture("drawn");
    phase = "drawn again";
    TblDrawTable(t);
    number("font", "after drawn again", FntGetFont());
    picture("drawn again");
    probeEnd();
    return 0;
}
