/*
 * 178 calls in a pseudo-random order, seed 1, that change what three
 * fields hold, of several lines, of one, and of several in the bold font:
 * characters typed, text put in and taken out, given by handle and let
 * go of, freed and compacted, the rectangle and the font set. After each
 * the field's length and block, its text's chunk's size, locks and place,
 * its lines' chunk's size and place, the dynamic heap's free bytes and
 * largest chunk; and the heap's chunks gone and new: offset from the
 * heap's start, size, slack, flags, locks and handle's offset. Then the
 * form deleted.
 */

#include "probe.h"

MemPtr MemHeapPtr(UInt16 heapID) SYS_TRAP(sysTrapMemHeapPtr);

#define MOST 90

static UInt32 before[MOST][3], after[MOST][3];
static UInt16 had, has;

static UInt16 walk(UInt32 (*to)[3])
{
    UInt8 *heap = MemHeapPtr(0), *at = heap + 12 + 4L * *(UInt16 *)(heap + 6);
    UInt16 n = 0;

    while ((*(UInt32 *)at & 0xFFFFFFL) && n < MOST) {
        if (!(*at & 0x80)) {
            to[n][0] = at - heap;
            to[n][1] = ((UInt32 *)at)[0] & 0x0FFFFFFFL;
            to[n++][2] = ((UInt32 *)at)[1];
        }
        at += *(UInt32 *)at & 0xFFFFFFL;
    }
    return n;
}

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

static Boolean in(UInt32 *chunk, UInt32 (*among)[3], UInt16 count)
{
    UInt16 i;

    for (i = 0; i < count; i++)
        if (among[i][0] == chunk[0] && among[i][1] == chunk[1] && among[i][2] == chunk[2])
            return true;
    return false;
}

static void tell(const Char *call)
{
    UInt16 i;
    Char *p = probeResult;

    has = walk(after);
    *p = 0;
    for (i = 0; i < had; i++)
        if (!in(before[i], after, has)) {
            *p++ = '-';
            p = next(p, before[i][0]);
        }
    for (i = 0; i < has; i++)
        if (!in(after[i], before, had)) {
            UInt32 back = (after[i][2] & 0xFFFFFFL) * 2;

            *p++ = '+';
            p = next(p, after[i][0]);
            p = next(p, after[i][1] & 0xFFFFFFL);
            p = next(p, after[i][1] >> 24);
            p = next(p, after[i][2] >> 28);
            p = next(p, after[i][2] >> 24 & 15);
            p = next(p, back ? (Int32)(after[i][0] - back) : -1);
        }
    probe("heap", call, probeResult);
    had = walk(before);
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60], text[120];
    FormType *form;
    FieldType *field;
    UInt16 step, i;
    UInt32 most, left;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(4000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    for (i = 0; i < sizeof text - 1; i++)
        text[i] = i % 7 == 6 ? ' ' : i % 31 == 30 ? '\n' : 'a' + i % 26;
    had = walk(before);
    for (step = 0; step < 178; step++) {
        UInt16 which = any(3), a = any(8), length, from, call = any(24);
        const Char *name;
        Char *p = args;
        MemHandle h, was;
        EventType event;
        RectangleType r;
        void *lines;

        field = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 4001 + which));
        length = FldGetTextLength(field);
        from = any(length + 1);
        p = next(p, step);
        p = next(p, which);
        p = next(p, a);
        next(p, from);
        switch (call) {
        case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
            name = "typed";
            FldSetInsertionPoint(field, from);
            MemSet(&event, sizeof event, 0);
            event.eType = keyDownEvent;
            for (i = 0; i <= a * 2; i++) {
                event.data.keyDown.chr = 'a' + i;
                FldHandleEvent(field, &event);
            }
            break;
        case 9: case 10: case 11:
            name = "FldInsert";
            FldSetInsertionPoint(field, from);
            FldInsert(field, text, 1 + a * 6);
            break;
        case 12: case 13:
            name = "FldDelete";
            if (length)
                FldDelete(field, from, from + any(length - from + 1));
            break;
        case 14:
            name = "FldSetTextHandle";
            was = FldGetTextHandle(field);
            h = MemHandleNew(1 + a * 5);
            MemSet(MemHandleLock(h), 1 + a * 5, 0);
            MemMove(MemHandleLock(h), text, a * 3);
            MemHandleUnlock(h);
            MemHandleUnlock(h);
            FldSetTextHandle(field, h);
            if (was)
                MemHandleFree(was);
            break;
        case 15:
            name = "FldSetTextHandle none";
            was = FldGetTextHandle(field);
            FldSetTextHandle(field, NULL);
            if (was)
                MemHandleFree(was);
            break;
        case 16:
            name = "FldFreeMemory";
            FldFreeMemory(field);
            break;
        case 17: case 18:
            name = "FldCompactText";
            FldCompactText(field);
            break;
        case 19:
            name = "FldSetBounds";
            RctSetRectangle(&r, 4, 18 + which * 40, 90 + a * 4, which == 1 ? 12 : 15 + from % 50);
            FldSetBounds(field, &r);
            break;
        case 20:
            name = "FldSetFont";
            FldSetFont(field, a % 3);
            break;
        case 21:
            name = "FldRecalculateField";
            FldRecalculateField(field, true);
            break;
        case 22:
            name = "FldDrawField";
            FldDrawField(field);
            break;
        default:
            name = "FrmSetFocus";
            if (a & 1)
                FrmSetFocus(form, FrmGetObjectIndex(form, 4001 + which));
            else
                FrmSetFocus(form, noFocus);
        }
        h = FldGetTextHandle(field);
        lines = *(void **)((UInt8 *)field + 20);
        p = next(probeResult, FldGetTextLength(field));
        p = next(p, FldGetTextAllocatedSize(field));
        p = next(p, h ? (Int32)MemHandleSize(h) : -1);
        p = next(p, h ? (Int32)MemHandleLockCount(h) : -1);
        p = next(p, (Int32)FldGetTextPtr(field));
        p = next(p, lines ? (Int32)MemPtrSize(lines) : -1);
        p = next(p, (Int32)lines);
        MemHeapFreeBytes(0, &left, &most);
        p = next(p, left);
        next(p, most);
        probe(name, args, probeResult);
        tell(args);
    }
    FrmDeleteForm(form);
    MemHeapFreeBytes(0, &left, &most);
    probeNumber(probeResult, left);
    probe("FrmDeleteForm", "", probeResult);
    tell("deleted");
    probeEnd();
    return 0;
}
