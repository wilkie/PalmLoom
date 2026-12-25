/*
 * As trapcost, of text put in a field and taken out: in a field 160 wide
 * and 12 lines high, underlined, with 10 lines of 30 characters put in
 * by FldInsert, FldInsert of a character and FldDelete of it, at the
 * first line's start, the fifth's and the last's end, 10 times each; the
 * same with 10 lines of 10; and FldDelete of the first line and its
 * newline and FldInsert of them back, 10 times. 10 of TimGetTicks for
 * the loop's own measure. The text's length after each.
 */

#include "probe.h"

#define TIMES 10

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

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *field(UInt16 id)
{
    FormType *form = FrmGetActiveForm();
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static void lines(Int16 count, Int16 length)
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

static void inserts(FieldType *f, const Char *what, UInt16 at)
{
    Int16 i;
    start();
    for (i = 0; i < TIMES; i++) {
        FldSetInsertionPoint(f, at);
        FldInsert(f, "x", 1);
        FldDelete(f, at, at + 1);
    }
    report(what);
    number("length", what, FldGetTextLength(f));
}

static void each(FieldType *f, const Char *what, Int16 length)
{
    Char label[48];
    UInt16 line = (UInt16)(length + 1);
    lines(10, length);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
    StrCopy(label, what);
    StrCat(label, ", first's start");
    inserts(f, label, 0);
    StrCopy(label, what);
    StrCat(label, ", fifth's end");
    inserts(f, label, 4 * line + length);
    StrCopy(label, what);
    StrCat(label, ", last's end");
    inserts(f, label, FldGetTextLength(f));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;
    FormType *form;
    FieldType *f;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(2200);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = field(2201);

    start();
    for (i = 0; i < TIMES; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 10");

    each(f, "10 of 30", 30);
    each(f, "10 of 10", 10);

    start();
    for (i = 0; i < TIMES; i++) {
        FldDelete(f, 0, 11);
        FldSetInsertionPoint(f, 0);
        FldInsert(f, text, 11);
    }
    report("the first line out and back");
    number("length", "the first line out and back", FldGetTextLength(f));
    probeEnd();
    return 0;
}
