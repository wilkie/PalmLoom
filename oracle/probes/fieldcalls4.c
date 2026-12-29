/*
 * Three fields, of several lines, of one, and of several not underlined in
 * the bold font, given 60 calls in a pseudo-random order, seed 1, each
 * with arguments within what the field holds: each call, what it answers,
 * and after it the field's length, insertion point, selection, scroll
 * position, scrollable ways, scroll values and blank lines; and the screen
 * by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static UInt32 seed = 1UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return below ? (UInt16)((seed >> 16) % below) : 0;
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static const Char *const words[] = {
    "a", "word ", "two words", "\n", "a line\nand another", "longer than one line of it is, by far ", "",
};

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *field;
    UInt16 step, which, length, from, to, value, max, page, call;
    Int32 answer;
    Char args[80], *p;
    const Char *name;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    for (which = 0; which < 3; which++)
        FldInsert(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4001 + which)), "Some words to begin", 19);
    for (step = 0; step < 60; step++) {
        which = any(4) == 0 ? 1 : any(2) * 2;
        field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4001 + which));
        length = FldGetTextLength(field);
        from = any(length + 1);
        to = from + any(length - from + 1);
        answer = 0;
        call = any(18);
        p = args;
        p = next(p, step);
        p = next(p, which);
        p = next(p, from);
        p = next(p, to);
        switch (call) {
        case 0: case 1: case 2:
            name = "FldInsert";
            value = any(7);
            next(p, value);
            answer = FldInsert(field, words[value], StrLen(words[value]));
            break;
        case 3:
            name = "FldDelete";
            FldDelete(field, from, to);
            break;
        case 4: case 5:
            name = "FldSetSelection";
            FldSetSelection(field, from, to);
            break;
        case 6:
            name = "FldSetInsPtPosition";
            FldSetInsPtPosition(field, from);
            break;
        case 7:
            name = "FldSetInsertionPoint";
            FldSetInsertionPoint(field, from);
            break;
        case 8: case 9:
            name = "FldSetScrollPosition";
            FldSetScrollPosition(field, from);
            break;
        case 10: case 11:
            name = "FldScrollField";
            value = 1 + any(3);
            next(p, value);
            if (FldScrollable(field, from & 1 ? winUp : winDown))
                FldScrollField(field, value, from & 1 ? winUp : winDown);
            else
                answer = -1;
            break;
        case 12:
            name = "FrmSetFocus";
            FrmSetFocus(form, FrmGetObjectIndex(form, 4001 + which));
            break;
        case 13:
            name = "FldReleaseFocus";
            FldReleaseFocus(field);
            break;
        case 14:
            name = "FldSetFont";
            value = any(3);
            next(p, value);
            FldSetFont(field, value);
            break;
        case 15:
            name = "FldUndo";
            FldUndo(field);
            break;
        case 16:
            name = "FldCut and FldPaste";
            FldCut(field);
            FldPaste(field);
            break;
        default:
            name = "FldDrawField";
            FldEraseField(field);
            FldDrawField(field);
        }
        p = next(probeResult, answer);
        p = next(p, FldGetTextLength(field));
        p = next(p, FldGetInsPtPosition(field));
        FldGetSelection(field, &from, &to);
        p = next(p, from);
        p = next(p, to);
        p = next(p, FldGetScrollPosition(field));
        *p++ = FldScrollable(field, winUp) ? 'u' : '-';
        *p++ = FldScrollable(field, winDown) ? 'd' : '-';
        *p++ = ' ';
        value = max = page = 0;
        if (which != 1)
            FldGetScrollValues(field, &value, &max, &page);
        p = next(p, value);
        p = next(p, max);
        p = next(p, page);
        next(p, FldGetNumberOfBlankLines(field));
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
