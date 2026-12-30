/*
 * The Imc calls, which read and write the text of vCards and the like
 * through routines of the program's: ImcReadFieldNoSemicolon,
 * ImcReadFieldQuotablePrintable, ImcReadPropertyParameter,
 * ImcSkipAllPropertyParameters, ImcReadWhiteSpace, ImcWriteQuotedPrintable,
 * ImcWriteNoSemicolon and ImcStringIsAscii: texts escaped, encoded well and
 * badly, folded, cut at the most, empty.
 */

#include "probe.h"


typedef UInt16 (*GetChar)(const void *stream);
typedef void (*PutString)(void *stream, const Char *text);

extern Char *ReadNoSemicolon(void *stream, GetChar get, UInt16 *c, UInt16 most)
    SYS_TRAP(sysTrapImcReadFieldNoSemicolon);
extern Char *ReadQuotable(void *stream, GetChar get, UInt16 *c, Char stop, Boolean quoted, UInt16 most)
    SYS_TRAP(sysTrapImcReadFieldQuotablePrintable);
extern void ReadParameter(void *stream, GetChar get, UInt16 *c, Char *name, Char *value)
    SYS_TRAP(sysTrapImcReadPropertyParameter);
extern void SkipParameters(void *stream, GetChar get, UInt16 *c, Char *identifier, Boolean *quoted)
    SYS_TRAP(sysTrapImcSkipAllPropertyParameters);
extern void ReadWhite(void *stream, GetChar get, const UInt16 *attributes, UInt16 *c)
    SYS_TRAP(sysTrapImcReadWhiteSpace);
extern void WriteQuoted(void *stream, PutString put, const Char *text, Boolean noSemicolons)
    SYS_TRAP(sysTrapImcWriteQuotedPrintable);
extern void WriteNoSemicolon(void *stream, PutString put, const Char *text)
    SYS_TRAP(sysTrapImcWriteNoSemicolon);
extern Boolean AsciiOnly(const Char *text)
    SYS_TRAP(sysTrapImcStringIsAscii);

extern const UInt16 *Attributes(void)
    SYS_TRAP(sysTrapGetCharAttr);

typedef struct {
    const Char *text;
    UInt16 at, reads;
} Source;

static UInt16 get(const void *stream)
{
    Source *s = (Source *)stream;

    s->reads++;
    if (!s->text[s->at])
        return 0xFFFF;
    return (UInt8)s->text[s->at++];
}

static Source from;
static UInt16 c;

static void start(const Char *text)
{
    from.text = text;
    from.at = from.reads = 0;
    c = get(&from);
}

/* The character left, how many were read, and a field and its chunk. */
static Char *left(Char *p)
{
    p = probeNumber(p, (Int16)c);
    *p++ = ' ';
    return probeNumber(p, from.reads);
}

static void field(const Char *function, const Char *args, Char *text)
{
    Char *p = left(probeResult);
    UInt16 length;

    *p++ = ' ';
    if (!text)
        StrCopy(p, "nil");
    else {
        length = StrLen(text);
        p = probeNumber(p, MemPtrSize(text));
        *p++ = ' ';
        probeHex(p, (UInt8 *)text, length < 60 ? length : 60);
        MemPtrFree(text);
    }
    probe(function, args, probeResult);
}

static void noSemicolon(const Char *args, const Char *text, UInt16 most)
{
    start(text);
    field("ImcReadFieldNoSemicolon", args, ReadNoSemicolon(&from, get, &c, most));
}

static void quotable(const Char *args, const Char *text, Char stop, Boolean quoted, UInt16 most)
{
    start(text);
    field("ImcReadFieldQuotablePrintable", args, ReadQuotable(&from, get, &c, stop, quoted, most));
}

static void parameter(const Char *args, const Char *text, Boolean named)
{
    Char name[40], value[40], *p;

    MemSet(name, sizeof name, 0);
    MemSet(value, sizeof value, 0);
    start(text);
    ReadParameter(&from, get, &c, named ? name : 0, value);
    p = left(probeResult);
    *p++ = ' ';
    p = StrCopy(p, name) + StrLen(name);
    *p++ = '/';
    StrCopy(p, value);
    probe("ImcReadPropertyParameter", args, probeResult);
}

static void skip(const Char *args, const Char *text)
{
    Char identifier[40], *p;
    Boolean quoted = false;

    MemSet(identifier, sizeof identifier, 0);
    start(text);
    SkipParameters(&from, get, &c, identifier, &quoted);
    p = left(probeResult);
    *p++ = ' ';
    p = probeNumber(p, quoted);
    *p++ = ' ';
    StrCopy(p, identifier);
    probe("ImcSkipAllPropertyParameters", args, probeResult);
}

static void white(const Char *args, const Char *text)
{
    start(text);
    ReadWhite(&from, get, Attributes(), &c);
    left(probeResult);
    probe("ImcReadWhiteSpace", args, probeResult);
}

/* What is written, each put after a bar. */
static Char written[700];

static void put(void *stream, const Char *text)
{
    StrCat(written, "|");
    StrCat(written, text);
}

static void shown(const Char *function, const Char *args)
{
    UInt16 length = StrLen(written), at, some;
    Char part[60], *p;

    for (at = 0; !at || at < length; at += some) {
        some = length - at < 60 ? length - at : 60;
        p = StrCopy(part, args) + StrLen(args);
        *p++ = ' ';
        probeNumber(p, at);
        if (some)
            probeHex(probeResult, (UInt8 *)written + at, some);
        else {
            StrCopy(probeResult, "nothing");
            some = 60;
        }
        probe(function, part, probeResult);
    }
    written[0] = 0;
}

static void writes(const Char *args, const Char *text)
{
    probeNumber(probeResult, AsciiOnly(text));
    probe("ImcStringIsAscii", args, probeResult);
    WriteNoSemicolon(0, put, text);
    shown("ImcWriteNoSemicolon", args);
    WriteQuoted(0, put, text, false);
    shown("ImcWriteQuotedPrintable", args);
    WriteQuoted(0, put, text, true);
    shown("ImcWriteQuotedPrintable, no semicolons", args);
}

#define LONG "The quick brown fox jumps over the lazy dog and goes on until the line is long enough"

static void reading(void)
{
    noSemicolon("plain", "Smith;John\r\n", 100);
    noSemicolon("spaces first", " \t Smith\r\n", 100);
    noSemicolon("escaped", "a\\;b\\\\c\\nd;e", 100);
    noSemicolon("folded", "one\\\r\ntwo\nthree\r", 100);
    noSemicolon("empty", ";next", 100);
    noSemicolon("nothing", "", 100);
    noSemicolon("spaces alone", "  \r\n", 100);
    noSemicolon("cut at 5", "abcdefghij;", 5);
    noSemicolon("cut at 20", LONG ";", 20);
    noSemicolon("15", "123456789012345;", 100);
    noSemicolon("16", "1234567890123456;", 100);
    noSemicolon("long", LONG, 200);
    noSemicolon("none at all", "abc;", 0);

    quotable("plain", "a=41;b\r\n", ';', false, 100);
    quotable("quoted", "a=41=e9=E9=3Bz;b", ';', true, 100);
    quotable("soft break", "one=\r\ntwo;", ';', true, 100);
    quotable("break and quoted", "=\r\n=41b\r\n", 10, true, 100);
    quotable("quoted break", "x=0D=0A=\r\ny\r\n", ';', true, 100);
    quotable("badly quoted", "a=G1b=4Gc==41;", ';', true, 100);
    quotable("ended in one", "ab=", ';', true, 100);
    quotable("ended in half of one", "ab=4", ';', true, 100);
    quotable("break ended", "ab=\r", ';', true, 100);
    quotable("no line feed after", "ab=\rcd;", ';', true, 100);
    quotable("spaces first", " \t =20a ;", ';', true, 100);
    quotable("empty", ";", ';', true, 100);
    quotable("stopped at a return", "ab\r\n", 13, true, 100);
    quotable("cut at 4", "=41=42=43=44=45=46;", ';', true, 4);
    quotable("long", LONG, ';', true, 200);

    parameter("a name and value", ";TYPE=HOME;X:rest", true);
    parameter("from its start", "TYPE=HOME;X:rest", true);
    parameter("a value", "HOME:rest", true);
    parameter("spaces", " TY PE\t= HO ME :", true);
    parameter("two values", "A=B=C:", true);
    parameter("no name asked", "TYPE=HOME;", false);
    parameter("a line's end", "HO\r\nME", true);
    parameter("an end", "TYPE=HOME", true);

    skip("one", ";ENCODING=QUOTED-PRINTABLE:text");
    skip("some", ";TYPE=HOME;quoted-printable;WORK:text");
    skip("none", ":text");
    skip("others", ";TYPE=HOME:text");
    skip("no end", ";TYPE=HOME");

    white("spaces", " \t\r\n  x y");
    white("none", "x");
    white("nothing", "");
    white("spaces and an end", "   ");
    white("controls", "\001\002 z");
}

static void writing(void)
{
    writes("plain", "Smith");
    writes("empty", "");
    writes("semicolon", "a;b\\c");
    writes("lines", "one\ntwo\n");
    writes("space first", " one");
    writes("space last", "one ");
    writes("tab last", "one\ttwo\t");
    writes("accents", "caf\351 \340 la");
    writes("accents and lines", "caf\351\n\340=la;");
    writes("76", "1234567890123456789012345678901234567890123456789012345678901234567890123456");
    writes("77", "12345678901234567890123456789012345678901234567890123456789012345678901234567");
    writes("long", LONG "=" LONG);
    writes("many quoted", "=\001=\002=\003=\004=\005=\006=\007=\010=\011=\013=\014=\015=\016=\017=\020");
    writes("a line near the end", "123456789012345678901234567890123456789012345678901234567890123456789\nb");
    probeNumber(probeResult, AsciiOnly(0));
    probe("ImcStringIsAscii", "nil", probeResult);
    WriteNoSemicolon(0, put, 0);
    shown("ImcWriteNoSemicolon", "nil");
    WriteQuoted(0, put, 0, false);
    shown("ImcWriteQuotedPrintable", "nil");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    reading();
    writing();
    probeEnd();
    return 0;
}
