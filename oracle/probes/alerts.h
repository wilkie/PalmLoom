/*
 * The system's fatal errors caught: ErrDisplayFileLineMsg patched, to
 * record what it is given and throw. ALERTS(function, args, call) makes the
 * call and records its answer, or the error it ends in. A routine thrown
 * out of leaves what it had reserved so.
 */

#ifndef ALERTS_H
#define ALERTS_H

#include "probe.h"

static void *alertsOld;

static void alertsPatch(const Char *file, UInt16 line, const Char *message)
{
    Char *p = probeResult;

    StrCopy(p, file);
    p += StrLen(p);
    *p++ = ':';
    probeNumber(p, line);
    p += StrLen(p);
    *p++ = ' ';
    StrCopy(p, message);
    ErrThrow(1);
}

static void alertsOpen(void)
{
    alertsOld = SysGetTrapAddress(sysTrapErrDisplayFileLineMsg);
    SysSetTrapAddress(sysTrapErrDisplayFileLineMsg, alertsPatch);
}

static void alertsClose(void)
{
    SysSetTrapAddress(sysTrapErrDisplayFileLineMsg, alertsOld);
}

#define ALERTS(function, args, call) \
    do { \
        ErrTry { \
            Int32 answer_ = (Int32)(call); \
            probeNumber(probeResult, answer_); \
            probe(function, args, probeResult); \
        } ErrCatch(error_) { \
            if (error_) \
                probe(function, args, probeResult); \
        } ErrEndCatch \
    } while (0)

#endif
