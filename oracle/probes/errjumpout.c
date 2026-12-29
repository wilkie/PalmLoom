/*
 * ErrThrow out of code the system called: a sort's comparator, a sort
 * inside one, and a form's handler that FrmDispatchEvent called, itself
 * and by a sort in it; the error caught, how often each was called, and
 * that the same calls work after.
 */

#include "probe.h"

static UInt16 calls;
static Int16 throwing, deep;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void sort(void);

static Int16 compare(void *a, void *b, Int32 other)
{
    calls++;
    if (deep > 0) {
        deep--;
        sort();
    }
    if (throwing > 0 && --throwing == 0)
        ErrThrow(1000 + calls);
    return *(Int16 *)a - *(Int16 *)b;
}

static void sort(void)
{
    Int16 numbers[6];
    UInt16 i;

    for (i = 0; i < 6; i++)
        numbers[i] = (Int16)(i * 5 % 6);
    SysInsertionSort(numbers, 6, 2, compare, 0);
    for (i = 1; i < 6; i++)
        if (numbers[i - 1] > numbers[i])
            number("sorted", "", 0);
}

static Boolean handler(EventType *event)
{
    if (event->data.menu.itemID == 1)
        ErrThrow(77);
    if (event->data.menu.itemID == 2) {
        throwing = 3;
        sort();
    }
    if (event->data.menu.itemID == 3)
        sort();
    return true;
}

static void attempt(const Char *name, FormPtr form, UInt16 item)
{
    volatile Int32 caught = 0;
    volatile Int16 after = 0;
    EventType event;

    calls = 0;
    MemSet(&event, sizeof(event), 0);
    event.eType = menuEvent;
    event.data.menu.itemID = item;
    ErrTry {
        if (form)
            after = FrmDispatchEvent(&event) ? 1 : 2;
        else {
            sort();
            after = 1;
        }
    } ErrCatch(err) {
        caught = err;
    } ErrEndCatch
    number("caught", name, caught);
    number("after", name, after);
    number("calls", name, calls);
    number("list empty", name, *ErrExceptionList() == 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    attempt("sort", 0, 0);
    throwing = 4;
    attempt("sort, thrown", 0, 0);
    throwing = 9;
    deep = 1;
    attempt("sort in a sort, thrown", 0, 0);
    deep = 0;
    throwing = 0;
    attempt("sort after", 0, 0);
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handler);
    attempt("handler", form, 0);
    attempt("handler, thrown", form, 1);
    attempt("handler, after", form, 3);
    attempt("sort in a handler, thrown", form, 2);
    attempt("handler, last", form, 3);
    number("active", "", FrmGetActiveForm() == form);
    probeEnd();
    return 0;
}
