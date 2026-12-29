/*
 * Keys while LstPopupList waits, queued by EvtEnqueueKey before it is
 * called: what it answers, and the list's selection and top item after;
 * where the keys leave it open, it pictured (picture.h) and the pen put
 * down beside it.
 *
 * * `search`: a list of the SEARCH kind, twelve items by name: letters
 *   that two items begin with, that one does and that none does, in
 *   capitals and not, taken back with a backspace, and a linefeed, with
 *   and without an item found.
 * * `plain`: a list without it.
 * * `commands`: the scroll buttons' keys, past each end; the menu's; and
 *   the next field's.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static FormType *form;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void pop(const Char *name, UInt16 id, const Char *keys, const UInt16 *commands, Boolean left)
{
    ListType *list = (ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));

    LstSetSelection(list, 1);
    LstSetTopItem(list, 1);
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    for (; *keys; keys++)
        EvtEnqueueKey((UInt8)*keys, 0, 0);
    for (; commands && *commands; commands++)
        EvtEnqueueKey(*commands, 0, commandKeyMask);
    if (left) {
        pictureLater(name, 500);
        probe("pen", "tap 10 120 after 800", "100");
    }
    number("LstPopupList", name, LstPopupList(list));
    number("selection", name, LstGetSelection(list));
    number("top", name, list->topItem);
    /* The pen up again before the next. */
    SysTaskDelay(30);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 down[] = { pageDownChr, 0 };
    static const UInt16 downs[] = { pageDownChr, pageDownChr, 0 };
    static const UInt16 past[] = { pageDownChr, pageDownChr, pageDownChr, pageDownChr, 0 };
    static const UInt16 up[] = { pageUpChr, 0 };
    static const UInt16 back[] = { pageDownChr, pageDownChr, pageUpChr, 0 };
    static const UInt16 low[] = { 0x101, 0 };
    static const UInt16 menu[] = { vchrMenu, 0 };
    static const UInt16 next[] = { nextFieldChr, 0 };

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2800);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    probeNote("search");
    pop("b", 2801, "b", 0, true);
    pop("b and a linefeed", 2801, "b\n", 0, false);
    pop("bl", 2801, "bl", 0, false);
    pop("f", 2801, "f", 0, false);
    pop("z", 2801, "z", 0, true);
    pop("lz", 2801, "lz", 0, true);
    pop("AP", 2801, "AP", 0, true);
    pop("apr", 2801, "apr", 0, false);
    pop("b taken back", 2801, "b\b\n", 0, true);
    pop("al taken back", 2801, "ap\b\n", 0, false);
    pop("a digit and a dot", 2801, "5.", 0, true);
    pop("a linefeed", 2801, "\n", 0, false);
    pop("b and down", 2801, "b", down, true);

    probeNote("plain");
    pop("plain b and a linefeed", 2802, "b\n", 0, true);

    probeNote("commands");
    pop("down", 2802, "", down, true);
    pop("down twice", 2802, "", downs, true);
    pop("down past", 2802, "", past, true);
    pop("up", 2802, "", up, true);
    pop("down and up", 2802, "", back, true);
    pop("0x101", 2802, "", low, true);
    pop("menu", 2802, "", menu, false);
    pop("next field", 2802, "", next, false);

    picture("after");
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
