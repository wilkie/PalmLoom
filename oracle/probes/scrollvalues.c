/*
 * A field's scroll values as its text moves: a field of four lines given
 * seven lines of text, each ending in a linefeed, one empty; then the
 * insertion point put at the start, and the text inserted there again, as
 * a Paste puts it, which leaves the insertion point at the start of a
 * line below what shows; then scrolled to a line in the middle, and down.
 * Then other texts, each scrolled to its second line and its third: lines
 * without an empty one or a linefeed at the end; with the linefeed at the
 * end; with the empty line but not the linefeed. After each:
 * FldGetScrollValues, FldGetScrollPosition, FldGetTextHeight and
 * FldGetNumberOfBlankLines; and the insertion point, but after the field
 * is scrolled, where it is what the field kept of a line no longer the
 * same. The form is in scrollvalues.rcp.
 */

#include "probe.h"

static FormType *form;

static Char *field(Char *p, Int32 value)
{
    *p++ = ' ';
    return probeNumber(p, value);
}

static void values(const Char *name, FieldType *f, Boolean insertion)
{
    UInt16 scroll, text, shown;
    Char *p;

    FldGetScrollValues(f, &scroll, &text, &shown);
    p = probeNumber(probeResult, scroll);
    p = field(p, text);
    p = field(p, shown);
    p = field(p, FldGetScrollPosition(f));
    p = field(p, FldGetTextHeight(f));
    p = field(p, FldGetNumberOfBlankLines(f));
    if (insertion) {
        p = field(p, FldGetInsPtPosition(f));
        probe("values text shown position height blank insertion", name, probeResult);
    } else {
        probe("values text shown position height blank", name, probeResult);
    }
}

/* The field's text replaced, then scrolled to its second line and its
   third, each "One\n" or "Two\n" four long. */
static void other(FieldType *f, const Char *name, const Char *text)
{
    Char args[32];

    FldDelete(f, 0, FldGetTextLength(f));
    FldInsert(f, text, StrLen(text));
    StrCopy(args, name);
    values(args, f, true);
    FldSetScrollPosition(f, 4);
    StrCat(args, " second");
    values(args, f, false);
    FldSetScrollPosition(f, 8);
    StrCopy(args, name);
    StrCat(args, " third");
    values(args, f, false);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char lines[] = "One\nTwo\n\nThree\nFour\nFive\nSix\n";
    FieldType *f;
    UInt16 length = StrLen(lines);

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1500);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1501));

    probeNote("values");
    values("empty", f, true);
    FldInsert(f, lines, length);
    values("inserted", f, true);
    FldSetInsPtPosition(f, 0);
    values("at the start", f, true);
    FldInsert(f, lines, length);
    values("inserted again", f, true);
    FldSetInsPtPosition(f, 4);
    values("at the second line", f, true);
    FldSetScrollPosition(f, 8);
    values("scrolled to the third", f, false);
    FldScrollField(f, 1, winDown);
    values("scrolled down", f, false);
    FldSetInsPtPosition(f, 2 * length);
    values("at the end", f, true);

    other(f, "plain", "One\nTwo\nThree\nFour\nFive\nSix");
    other(f, "ended", "One\nTwo\nThree\nFour\nFive\nSix\n");
    other(f, "empty", "One\nTwo\n\nThree\nFour\nFive\nSix");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
