/*
 * The arrow characters given by FldHandleEvent to a field of several
 * lines, some wrapped, one blank and the last after a linefeed, four shown
 * at a time: down from the start to the end and past it; up to the start
 * and past it, from a long line over shorter ones; left and right over a
 * wrap, a linefeed and either end; left and right after up has left the
 * insertion point past a short line's end; each with text selected; and
 * each with the insertion point scrolled away. After each, whether it was
 * handled, the insertion point's offset, the line scrolled to, the
 * selection, and where on the screen the insertion point is. Then left and
 * right, up and down in a field of one line.
 */

#include "probe.h"

static void key(FieldType *f, const Char *name, const Char *keys)
{
    EventType event;
    Char args[40];
    Char *p;
    UInt16 i, first, last;
    Int16 x, y;

    for (i = 0; keys[i]; i++) {
        MemSet(&event, sizeof event, 0);
        event.eType = keyDownEvent;
        event.data.keyDown.chr = keys[i] == 'u' ? 0x1E : keys[i] == 'd' ? 0x1F : keys[i] == 'l' ? 0x1C : 0x1D;
        StrCopy(args, name);
        StrCat(args, " ");
        p = args + StrLen(args);
        *p++ = keys[i];
        *p++ = ' ';
        probeNumber(p, i);
        p = probeNumber(probeResult, FldHandleEvent(f, &event));
        *p++ = ' ';
        p = probeNumber(p, FldGetInsPtPosition(f));
        *p++ = ' ';
        p = probeNumber(p, FldGetScrollPosition(f));
        FldGetSelection(f, &first, &last);
        *p++ = ' ';
        p = probeNumber(p, first);
        *p++ = ' ';
        p = probeNumber(p, last);
        InsPtGetLocation(&x, &y);
        *p++ = ' ';
        p = probeNumber(p, x);
        *p++ = ' ';
        probeNumber(p, y);
        probe("key", args, probeResult);
    }
}

static FieldType *filled(FormType *form, UInt16 id, const Char *text)
{
    FieldType *f = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    MemHandle h = MemHandleNew(200);

    StrCopy(MemHandleLock(h), text);
    MemHandleUnlock(h);
    FldSetTextHandle(f, h);
    FldDrawField(f);
    FrmSetFocus(form, FrmGetObjectIndex(form, id));
    return f;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(2600);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = filled(form, 2601, "one two three four five six seven eight\nab\n\nnine ten eleven twelve\nend\n");
    FldSetInsPtPosition(f, 0);
    key(f, "from the start", "uldddddddddddd");
    FldSetInsPtPosition(f, 60);
    key(f, "from a long line", "uuuuuuuuuu");
    FldSetInsPtPosition(f, 60);
    key(f, "short left", "uuul");
    FldSetInsPtPosition(f, 60);
    key(f, "short right", "uuur");
    FldSetInsPtPosition(f, 0);
    key(f, "right", "rrrrrrrrrrrrrrrrrr");
    key(f, "left", "lllllllll");
    FldSetInsPtPosition(f, 38);
    key(f, "over linefeeds", "rrrrrrllllll");
    FldSetInsPtPosition(f, 200);
    key(f, "end", "rldr");
    FldSetSelection(f, 5, 20);
    key(f, "selected left", "l");
    FldSetSelection(f, 5, 20);
    key(f, "selected right", "r");
    FldSetSelection(f, 5, 20);
    key(f, "selected up", "u");
    FldSetSelection(f, 5, 20);
    key(f, "selected down", "d");
    FldSetInsPtPosition(f, 3);
    FldScrollField(f, 4, winDown);
    key(f, "scrolled away", "r");
    FldSetInsPtPosition(f, 60);
    FldScrollField(f, 9, winUp);
    key(f, "scrolled away", "u");
    FldGrabFocus(f);
    f = filled(form, 2602, "one line");
    FldSetInsPtPosition(f, 7);
    key(f, "one line", "rrludl");
    FldSetSelection(f, 2, 5);
    key(f, "one line selected", "d");
    FldSetSelection(f, 2, 5);
    key(f, "one line selected", "l");
    probeEnd();
    return 0;
}
