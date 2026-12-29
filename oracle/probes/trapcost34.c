/*
 * As trapcost, of FldSetText and FldDrawField: plain fields 142 wide of
 * one line, two and nine, given text of 0, 1, 3, 10 and 20 characters on
 * a line, and 2, 5 and 10 lines of 10, in a form drawn, and two of them
 * before it is; each given one handle and another by turns, 500 times,
 * and then drawn 100.
 */

#include "probe.h"

#define TIMES 100
#define SETS 500

static UInt32 before;
static Char text[400];

static void start(void)
{
    before = TimGetTicks();
    while (TimGetTicks() == before)
        ;
    before = TimGetTicks();
}

static void report(const Char *name)
{
    probeNumber(probeResult, (Int32)(TimGetTicks() - before));
    probe("ticks", name, probeResult);
}

static FieldType *field(UInt16 id)
{
    FormType *form = FrmGetActiveForm();
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* Lines of a length, each but the last ended by a newline. */
static void lines(Char *text, Int16 count, Int16 length)
{
    Int16 i, j;
    Char *p = text;
    for (i = 0; i < count; i++) {
        for (j = 0; j < length; j++)
            *p++ = (Char)('a' + (i + j) % 26);
        if (i + 1 < count)
            *p++ = '\n';
    }
    *p = 0;
}

static MemHandle handles[2];

static void cost(UInt16 id, const Char *what, Int16 count, Int16 length, Boolean draw)
{
    FieldType *f = field(id);
    Char name[40];
    Int16 i;

    lines(text, count, length);
    for (i = 0; i < 2; i++) {
        handles[i] = MemHandleNew(StrLen(text) + 1);
        StrCopy(MemHandleLock(handles[i]), text);
        MemHandleUnlock(handles[i]);
    }
    start();
    for (i = 0; i < SETS; i++)
        FldSetText(f, handles[i & 1], 0, StrLen(text) + 1);
    StrCopy(name, "set, ");
    StrCat(name, what);
    report(name);
    if (draw) {
        FldDrawField(f);
        start();
        for (i = 0; i < TIMES; i++)
            FldDrawField(f);
        StrCopy(name, "drawn, ");
        StrCat(name, what);
        report(name);
    }
    FldSetText(f, 0, 0, 0);
    MemHandleFree(handles[0]);
    MemHandleFree(handles[1]);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(3400);
    FrmSetActiveForm(form);
    cost(3401, "one, 3, form not drawn", 1, 3, false);
    cost(3402, "two, 3, form not drawn", 1, 3, false);
    FrmDrawForm(form);
    cost(3401, "one, 0", 0, 0, true);
    cost(3401, "one, 1", 1, 1, true);
    cost(3401, "one, 3", 1, 3, true);
    cost(3401, "one, 10", 1, 10, true);
    cost(3401, "one, 20", 1, 20, true);
    cost(3402, "two, 0", 0, 0, true);
    cost(3402, "two, 1", 1, 1, true);
    cost(3402, "two, 3", 1, 3, true);
    cost(3402, "two, 10", 1, 10, true);
    cost(3402, "two, 20", 1, 20, true);
    cost(3402, "two, 10 by 2", 2, 10, true);
    cost(3403, "ten, 0", 0, 0, true);
    cost(3403, "ten, 1", 1, 1, true);
    cost(3403, "ten, 3", 1, 3, true);
    cost(3403, "ten, 10", 1, 10, true);
    cost(3403, "ten, 20", 1, 20, true);
    cost(3403, "ten, 10 by 2", 2, 10, true);
    cost(3403, "ten, 10 by 5", 5, 10, true);
    cost(3403, "ten, 10 by 10", 10, 10, true);
    probeEnd();
    return 0;
}
