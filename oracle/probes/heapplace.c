/*
 * Where things a program is given are, as addresses: each heap's start by
 * MemHeapPtr, the dynamic heap, the storage heap and the ROM's; two
 * chunks of 16 bytes by MemPtrNew; two handles of 16 by MemHandleNew and
 * their chunks locked; a form by FrmInitForm (of heapplace.rcp's); the
 * program's globals (its A5); its stack (a local's address); its own code
 * 1's handle, by DmGet1Resource, and where it is, locked. And the heap
 * each chunk is in, by MemPtrHeapID and MemHandleHeapID.
 */

#include "probe.h"

MemPtr MemHeapPtr(UInt16 heapID) SYS_TRAP(sysTrapMemHeapPtr);

static void place(const Char *args, const void *at, UInt16 heap)
{
    Char *p = probeResult;
    UInt32 value = (UInt32) at;
    Int16 i;

    for (i = 28; i >= 0; i -= 4)
        *p++ = "0123456789ABCDEF"[(value >> i) & 15];
    if (heap != 0xFFFF) {
        *p++ = ' ';
        p = probeNumber(p, heap);
    }
    *p = 0;
    probe("place", args, probeResult);
}

static void *globals(void)
{
    void *a5;
    asm("move.l %%a5,%0" : "=g" (a5));
    return a5;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    MemPtr chunk, chunk2;
    MemHandle handle, handle2, code;
    FormType *form;
    UInt16 local = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    place("heap 0", MemHeapPtr(0), 0xFFFF);
    place("heap 1", MemHeapPtr(1), 0xFFFF);
    place("heap 2", MemHeapPtr(2), 0xFFFF);
    chunk = MemPtrNew(16);
    place("MemPtrNew", chunk, MemPtrHeapID(chunk));
    chunk2 = MemPtrNew(16);
    place("MemPtrNew again", chunk2, 0xFFFF);
    handle = MemHandleNew(16);
    place("MemHandleNew", handle, MemHandleHeapID(handle));
    place("MemHandleLock", MemHandleLock(handle), 0xFFFF);
    handle2 = MemHandleNew(16);
    place("MemHandleNew again", handle2, 0xFFFF);
    place("MemHandleLock again", MemHandleLock(handle2), 0xFFFF);
    form = FrmInitForm(1000);
    place("FrmInitForm", form, MemPtrHeapID(form));
    place("globals", globals(), 0xFFFF);
    place("stack", &local, 0xFFFF);
    code = DmGet1Resource('code', 1);
    place("code 1's handle", code, MemHandleHeapID(code));
    place("code 1", MemHandleLock(code), 0xFFFF);
    MemHandleUnlock(code);
    DmReleaseResource(code);
    FrmDeleteForm(form);
    MemHandleUnlock(handle2);
    MemHandleFree(handle2);
    MemHandleUnlock(handle);
    MemHandleFree(handle);
    MemPtrFree(chunk2);
    MemPtrFree(chunk);

    probeEnd();
    return 0;
}
