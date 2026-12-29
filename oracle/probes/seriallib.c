/*
 * The Serial Library with nothing on the port, as terminals and file
 * exchangers use it: found; what each call says before it is open; opened,
 * and again; its settings, as opened and as set; its status; what is
 * received, with how long is waited; what is sent, and how long it takes;
 * its receive buffer set; its controls; closed, once and twice and again.
 *
 * The port is the one the records leave by. Setting it writes the transmit
 * register's upper half, and the host takes each such write for a byte of
 * nought: they stand before the names of the records after.
 */

#include "probe.h"
#include <SerialMgrOld.h>

static UInt16 serial;
static UInt8 buffer[600];

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void settings(const Char *name)
{
    SerSettingsType now;
    Char *p;

    MemSet(&now, sizeof(now), 0x55);
    p = probeNumber(probeResult, SerGetSettings(serial, &now));
    *p++ = ' ';
    p = probeNumber(p, now.baudRate);
    *p++ = ' ';
    p = probeHex(p, (UInt8 *)&now.flags, 4);
    *p++ = ' ';
    p = probeNumber(p, now.ctsTimeout);
    probe("SerGetSettings", name, probeResult);
}

static void status(const Char *name)
{
    Boolean cts = 0x55, dsr = 0x55;
    Char *p;

    p = probeNumber(probeResult, SerGetStatus(serial, &cts, &dsr));
    *p++ = ' ';
    p = probeNumber(p, cts);
    *p++ = ' ';
    p = probeNumber(p, dsr);
    probe("SerGetStatus", name, probeResult);
}

static void counts(const Char *name)
{
    UInt32 count = 0x5555;
    Char *p;

    p = probeNumber(probeResult, SerReceiveCheck(serial, &count));
    *p++ = ' ';
    p = probeNumber(p, count);
    probe("SerReceiveCheck", name, probeResult);
    count = 0x5555;
    p = probeNumber(probeResult, SerSendCheck(serial, &count));
    *p++ = ' ';
    p = probeNumber(p, count);
    probe("SerSendCheck", name, probeResult);
}

static void receive(const Char *name, UInt32 bytes, Int32 timeout)
{
    Err err = 0x55;
    UInt32 began, got;
    Char *p;

    began = TimGetTicks();
    got = SerReceive(serial, buffer, bytes, timeout, &err);
    began = TimGetTicks() - began;
    p = probeNumber(probeResult, got);
    *p++ = ' ';
    p = probeNumber(p, err);
    *p++ = ' ';
    p = probeNumber(p, (began + 2) / 5);
    probe("SerReceive", name, probeResult);
    began = TimGetTicks();
    p = probeNumber(probeResult, SerReceive10(serial, buffer, bytes, timeout));
    began = TimGetTicks() - began;
    *p++ = ' ';
    p = probeNumber(p, (began + 2) / 5);
    probe("SerReceive10", name, probeResult);
    began = TimGetTicks();
    p = probeNumber(probeResult, SerReceiveWait(serial, bytes, timeout));
    began = TimGetTicks() - began;
    *p++ = ' ';
    p = probeNumber(p, (began + 2) / 5);
    probe("SerReceiveWait", name, probeResult);
}

/* What is sent goes where the records go, and is one itself. */
static void sends(const Char *name)
{
    static Char line[] = "SerSend\tits own bytes\tsent\n";
    static Char other[] = "SerSend10\tits own bytes\tsent\n";
    Err err = 0x55;
    UInt32 sent;
    Char *p;

    sent = SerSend(serial, line, sizeof(line) - 1, &err);
    p = probeNumber(probeResult, sent);
    *p++ = ' ';
    p = probeNumber(p, err);
    *p++ = ' ';
    p = probeNumber(p, SerSendWait(serial, -1));
    probe("SerSend", name, probeResult);
    p = probeNumber(probeResult, SerSend10(serial, other, sizeof(other) - 1));
    *p++ = ' ';
    p = probeNumber(p, SerSendWait(serial, -1));
    probe("SerSend10", name, probeResult);
}

static void control(const Char *name, UInt16 op, UInt16 length)
{
    UInt32 value = 0x55555555;
    Char *p;

    p = probeNumber(probeResult, SerControl(serial, op, &value, &length));
    *p++ = ' ';
    p = probeHex(p, (UInt8 *)&value, 4);
    *p++ = ' ';
    p = probeNumber(p, length);
    probe("SerControl", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    SerSettingsType set;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    MemSet(buffer, sizeof(buffer), 'U');
    serial = 0xBEEF;
    number("SysLibFind", "error", SysLibFind("Serial Library", &serial));
    number("SysLibFind", "reference", serial);
    number("SerClose", "not open", SerClose(serial));
    number("SerOpen", "9600", SerOpen(serial, 0, 9600));
    settings("as opened");
    status("as opened");
    counts("as opened");
    number("SerClearErr", "as opened", SerClearErr(serial));
    receive("1, in 20", 1, 20);
    receive("10, in none", 10, 0);
    receive("none, in 20", 0, 20);
    status("after receiving");
    sends("9600");
    counts("after sending");
    set.baudRate = 19200;
    set.flags = serSettingsFlagBitsPerChar8 | serSettingsFlagStopBits1;
    set.ctsTimeout = 100;
    number("SerSetSettings", "19200, no handshake", SerSetSettings(serial, &set));
    settings("19200, no handshake");
    sends("19200");
    set.flags = serSettingsFlagBitsPerChar7 | serSettingsFlagParityOnM | serSettingsFlagParityEvenM
        | serSettingsFlagStopBits2 | serSettingsFlagRTSAutoM;
    set.baudRate = 1200;
    number("SerSetSettings", "1200, 7E2", SerSetSettings(serial, &set));
    settings("1200, 7E2");
    set.baudRate = 57600;
    set.flags = serDefaultSettings | serSettingsFlagCTSAutoM;
    number("SerSetSettings", "57600, CTS", SerSetSettings(serial, &set));
    settings("57600, CTS");
    status("57600, CTS");
    number("SerSetReceiveBuffer", "600", SerSetReceiveBuffer(serial, buffer, 600));
    counts("own buffer");
    number("SerSetReceiveBuffer", "none", SerSetReceiveBuffer(serial, 0, 0));
    SerReceiveFlush(serial, 1);
    number("SerReceiveWait", "more than its buffer", SerReceiveWait(serial, 513, 1));
    receive("600, in 5", 600, 5);
    number("SerSendFlush", "", SerSendFlush(serial));
    control("break status", serCtlBreakStatus, 2);
    control("start break", serCtlStartBreak, 0);
    control("break status, on", serCtlBreakStatus, 2);
    control("stop break", serCtlStopBreak, 0);
    control("most baud", serCtlMaxBaud, 4);
    control("handshake threshold", serCtlHandshakeThreshold, 4);
    control("first reserved", 0, 0);
    control("past the last", 99, 0);
    number("SerOpen", "port 1", SerOpen(serial, 1, 9600));
    number("SerOpen", "again", SerOpen(serial, 0, 4800));
    settings("opened again");
    number("SerClose", "once", SerClose(serial));
    number("SerClose", "twice", SerClose(serial));
    number("SerClose", "again", SerClose(serial));
    number("SerOpen", "115200, closed", SerOpen(serial, 0, 115200));
    settings("115200");
    number("SerClose", "last", SerClose(serial));
    probeEnd();
    return 0;
}
