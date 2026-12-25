/*
 * As trapcost, of a field drawn: FldDrawField of a field 160 wide and 12
 * lines high, underlined and not, with no text, a line of 10 and of 30
 * characters, 5 lines of 30, 10 of 10 and 10 of 30, each 20 times, the
 * text put in by FldInsert; the 10 of 30 pictured, and its text height.
 */

#include "probe.h"
#include "picture.h"

#define TIMES 20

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

/* The field's text taken away and the lines put in. */
static void give(FieldType *f, Int16 count, Int16 length)
{
    lines(text, count, length);
    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
}

static void draws(UInt16 id, const Char *what, Int16 count, Int16 length)
{
    FieldType *f = field(id);
    Int16 i;
    give(f, count, length);
    start();
    for (i = 0; i < TIMES; i++)
        FldDrawField(f);
    report(what);
    if (count == 10 && length == 30) {
        picture(what);
        number("text height", what, FldGetTextHeight(f));
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Int16 i;
    FormType *form;
    volatile UInt32 sink = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2200);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    start();
    for (i = 0; i < TIMES; i++)
        sink += TimGetTicks();
    report("TimGetTicks, 20");

    draws(2201, "underlined, none", 0, 0);
    draws(2201, "underlined, 1 of 10", 1, 10);
    draws(2201, "underlined, 1 of 30", 1, 30);
    draws(2201, "underlined, 5 of 30", 5, 30);
    draws(2201, "underlined, 10 of 10", 10, 10);
    draws(2201, "underlined, 10 of 30", 10, 30);
    FldDelete(field(2201), 0, FldGetTextLength(field(2201)));
    draws(2202, "plain, none", 0, 0);
    draws(2202, "plain, 1 of 10", 1, 10);
    draws(2202, "plain, 1 of 30", 1, 30);
    draws(2202, "plain, 5 of 30", 5, 30);
    draws(2202, "plain, 10 of 10", 10, 10);
    draws(2202, "plain, 10 of 30", 10, 30);
    probeEnd();
    return 0;
}
