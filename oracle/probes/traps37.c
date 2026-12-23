/*
 * More traps programs of the day call:
 *
 * * LstGetSelectionText of a list with no items, its texts nil, as Z-DOC
 *   asks of item 0: its answer, beside the long at address 0, which a nil
 *   table of texts would read; and of a list of three, item 5, beside the
 *   long after its texts' table.
 * * TblSetRowSelectable of rows of a table, as TareaPlus and ToDo PLUS
 *   call it: TblRowSelectable after each.
 */

#include "probe.h"

static void hex(const Char *function, const Char *args, UInt32 value)
{
    StrPrintF(probeResult, "%lx", value);
    probe(function, args, probeResult);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    ListPtr empty, three;
    TablePtr table;
    Char *text;
    Char **texts;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    three = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 2));
    empty = (ListPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3));
    table = (TablePtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4));

    LstSetListChoices(empty, 0, 0);
    text = LstGetSelectionText(empty, 0);
    hex("LstGetSelectionText", "empty, item 0", (UInt32)text);
    hex("long at", "0", *(UInt32 *)0);
    number("LstGetSelectionText", "empty, item 0, is the long at 0", (UInt32)text == *(UInt32 *)0);
    texts = (Char **)three->itemsText;
    text = LstGetSelectionText(three, 5);
    number("LstGetSelectionText", "three, item 5, is the long after", text == texts[5]);
    hex("LstGetSelectionText", "three, item 5", (UInt32)text);
    hex("LstGetSelectionText", "three, item -1", (UInt32)LstGetSelectionText(three, -1));
    number("LstGetSelectionText", "three, item 2, is its text", LstGetSelectionText(three, 2) == texts[2]);

    number("TblRowSelectable", "row 1 first", TblRowSelectable(table, 1));
    TblSetRowSelectable(table, 1, false);
    number("TblRowSelectable", "row 1 not", TblRowSelectable(table, 1));
    TblSetRowSelectable(table, 1, true);
    number("TblRowSelectable", "row 1 again", TblRowSelectable(table, 1));
    TblSetRowSelectable(table, 2, false);
    number("TblRowSelectable", "row 2 not", TblRowSelectable(table, 2));
    number("TblRowSelectable", "row 0 kept", TblRowSelectable(table, 0));
    probeEnd();
    return 0;
}
