/*
 * FldFreeMemory of a field whose text is a part of a chunk: a chunk of 32
 * bytes, "Hello" in it at an offset, given the field by FldSetText with a
 * block of a size; then FldFreeMemory, and after it the field's text
 * handle and length, and whether the chunk was freed: a new chunk of the
 * same size asked for after, given the same handle where it was. Four
 * ways: at the start filling the chunk, at the start not filling it, at
 * 4 to the end, at 4 not to the end. The form is in freememory.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void way(FieldType *f, const Char *name, UInt16 offset, UInt16 size)
{
    MemHandle h = MemHandleNew(32), again;
    Char *p = MemHandleLock(h);

    MemSet(p, 32, 0);
    StrCopy(p + offset, "Hello");
    MemHandleUnlock(h);
    FldSetText(f, h, offset, size);
    number("length", name, FldGetTextLength(f));
    FldFreeMemory(f);
    number("handle after", name, FldGetTextHandle(f) != 0);
    number("length after", name, FldGetTextLength(f));
    again = MemHandleNew(32);
    number("freed", name, again == h);
    MemHandleFree(again);
    if (again != h)
        MemHandleFree(h);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1800);
    FrmSetActiveForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1801));

    probeNote("free");
    way(f, "filling", 0, 32);
    way(f, "start", 0, 16);
    way(f, "to the end", 4, 28);
    way(f, "inside", 4, 16);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
