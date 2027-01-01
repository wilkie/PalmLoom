/*
 * FldInsert given one character more than its text has, its NUL, in a
 * field of one line, before the form is drawn and after. After each what
 * it answers, the text's length, the insertion point, and the screen by
 * hash (picture.h). In a field of several lines, drawn, the device never
 * comes back from it, so that is not here.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static const Char *const texts[3] = { "abc", "Words enough to go on for more than one line of it", "a\nb" };

static void inserted(UInt16 id, UInt16 which, const Char *when)
{
    FieldType *field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
    Char name[32], *p;
    Boolean put;

    StrPrintF(name, "%s %d %d", when, id, which);
    probeNote(name);
    FldDelete(field, 0, FldGetTextLength(field));
    put = FldInsert(field, texts[which], StrLen(texts[which]) + 1);
    p = probeNumber(probeResult, put);
    *p++ = ' ';
    p = probeNumber(p, FldGetTextLength(field));
    *p++ = ' ';
    probeNumber(p, FldGetInsPtPosition(field));
    probe("FldInsert", name, probeResult);
    picture(name);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 which;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    inserted(2001, 0, "undrawn");
    FrmDrawForm(form);
    for (which = 0; which < 3; which++)
        inserted(2001, which, "drawn");
    probeEnd();
    return 0;
}
