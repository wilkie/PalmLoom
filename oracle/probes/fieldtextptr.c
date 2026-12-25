/*
 * FldSetTextPtr on fields of more than one line, drawn by FrmDrawForm
 * with no text: one of six lines that cannot be edited and one of three
 * underlined that can. Each given "Read only text", a line, then
 * pictured: its text height and blank lines, and FldDrawField; then
 * FldRecalculateField without drawing, its height, blank lines and
 * FldDrawField again; then FldRecalculateField drawing. The first then
 * given two lines longer than it is wide, the same. Last, a field of
 * twelve lines on a form of its own, given text the same way: its text
 * height and blank lines.
 */

#include "probe.h"
#include "picture.h"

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

static void state(FieldType *f, const Char *what)
{
    number("text height", what, FldGetTextHeight(f));
    number("blank lines", what, FldGetNumberOfBlankLines(f));
}

static void given(UInt16 id, const Char *text, const Char *name)
{
    FieldType *f = field(id);
    Char what[48];
    StrCopy(what, name);
    StrCat(what, " set");
    FldSetTextPtr(f, (Char *)text);
    state(f, what);
    FldDrawField(f);
    picture(what);
    StrCopy(what, name);
    StrCat(what, " recalculated");
    FldRecalculateField(f, false);
    state(f, what);
    FldDrawField(f);
    picture(what);
    StrCopy(what, name);
    StrCat(what, " redrawn");
    FldRecalculateField(f, true);
    state(f, what);
    picture(what);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(2300);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    picture("drawn");
    given(2301, "Read only text", "six");
    given(2302, "Read only text", "three");
    given(2301, "The quick brown fox jumps over the lazy dog again and again, "
        "and then the dog jumps over the fox.", "six, long");
    FldSetTextPtr(field(2301), NULL);
    FldSetTextPtr(field(2302), NULL);
    FrmDeleteForm(form);
    form = FrmInitForm(2310);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FldSetTextPtr(field(2311), "Read only text");
    state(field(2311), "twelve set");
    FldSetTextPtr(field(2311), NULL);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
