/*
 * The Font Manager's measures of text: each font's metrics and the width
 * of every character in it, the width of strings, and where text wraps.
 * Nothing is drawn: what a glyph looks like is the ROM's, and is not
 * recorded (`oracle/README.md`, "Text").
 *
 * * `font`: for each of the eight fonts of Palm OS 3.0, its header and
 *   what the calls say of it.
 * * `widths`: each font's widths of the 256 characters, sixteen to a
 *   record, as bytes: FF is a character the font has not.
 * * `chars`: FntCharsWidth, FntLineWidth and FntCharsInWidth of strings.
 * * `wrap`: FntWordWrap, FntWordWrapReverseNLines and FntGetScrollValues.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* A string as an argument: printable, with \n and \t shown so and any
 * other byte as \xNN. */
static void shown(Char *out, const Char *text, Int16 length)
{
    Int16 i;

    for (i = 0; i < length; i++) {
        if (text[i] == '\n') {
            *out++ = '\\';
            *out++ = 'n';
        } else if (text[i] == '\t') {
            *out++ = '\\';
            *out++ = 't';
        } else if ((UInt8)text[i] < 0x20 || (UInt8)text[i] >= 0x7F) {
            static const Char digits[] = "0123456789ABCDEF";

            *out++ = '\\';
            *out++ = 'x';
            *out++ = digits[(UInt8)text[i] >> 4];
            *out++ = digits[(UInt8)text[i] & 15];
        } else {
            *out++ = text[i];
        }
    }
    *out = 0;
}

static const Char *const strings[] = {
    "",
    "a",
    "The quick brown fox jumps over the lazy dog.",
    "Hello\nworld, and more words after",
    "averyveryverylongwordwithoutanyspacesinit",
    "word  two   spaces    four",
    "tab\there\tand\tthere",
    "a-hyphenated-word goes on-and-on",
    "   leading spaces",
    "trailing spaces   ",
    "end\n",
    "\n\nblank lines\n\nhere",
    "slash/separated/path/name and more",
    "x\x80\x95\xA9\xFF",
};
#define STRINGS ((Int16)(sizeof strings / sizeof strings[0]))

static const Int16 widths[] = {0, 1, 5, 20, 37, 50, 100, 160};
#define WIDTHS ((Int16)(sizeof widths / sizeof widths[0]))

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Char args[160];
    Char *p;
    Int16 font, i, s, w;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("font");
    number("font", "at launch", FntGetFont());
    for (font = 0; font <= largeBoldFont; font++) {
        static const Char *const fields[] = {
            "fontType", "firstChar", "lastChar", "maxWidth", "kernMax", "nDescent",
            "fRectWidth", "fRectHeight", "owTLoc", "ascent", "descent", "leading",
            "rowWords"};
        const Int16 *header;

        number("set font", "the one before", FntSetFont((FontID)font));
        header = (const Int16 *)FntGetFontPtr();
        for (i = 0; i < 13; i++) {
            p = probeNumber(args, font);
            *p++ = ' ';
            StrCopy(p, fields[i]);
            number("font", args, header[i]);
        }
        p = probeNumber(args, font);
        StrCopy(p, " FntBaseLine");
        number("font", args, FntBaseLine());
        StrCopy(p, " FntCharHeight");
        number("font", args, FntCharHeight());
        StrCopy(p, " FntLineHeight");
        number("font", args, FntLineHeight());
        StrCopy(p, " FntAverageCharWidth");
        number("font", args, FntAverageCharWidth());
        StrCopy(p, " FntDescenderHeight");
        number("font", args, FntDescenderHeight());
        StrCopy(p, " FntGetFont");
        number("font", args, FntGetFont());
    }

    probeNote("widths");
    for (font = 0; font <= largeBoldFont; font++) {
        FntSetFont((FontID)font);
        for (i = 0; i < 256; i += 16) {
            UInt8 row[16];
            Int16 c;

            for (c = 0; c < 16; c++)
                row[c] = (UInt8)FntCharWidth((Char)(i + c));
            p = probeNumber(args, font);
            *p++ = ' ';
            probeNumber(p, i);
            probeHex(probeResult, row, 16);
            probe("widths", args, probeResult);
        }
    }

    probeNote("chars");
    for (font = 0; font <= 2; font++) {
        FntSetFont((FontID)font);
        for (s = 0; s < STRINGS; s++) {
            const Char *text = strings[s];
            Int16 length = (Int16)StrLen(text);
            Char *q;

            p = probeNumber(args, font);
            *p++ = ' ';
            *p++ = '"';
            shown(p, text, length);
            q = p + StrLen(p);
            *q++ = '"';
            *q = 0;
            number("FntCharsWidth", args, FntCharsWidth(text, length));
            number("FntLineWidth", args, FntLineWidth(text, length));
            for (w = 0; w < WIDTHS; w++) {
                Int16 width = widths[w], fitted = length;
                Boolean fits = 99;
                Char *r;

                FntCharsInWidth(text, &width, &fitted, &fits);
                *q = ' ';
                probeNumber(q + 1, widths[w]);
                r = probeNumber(probeResult, width);
                *r++ = ' ';
                r = probeNumber(r, fitted);
                *r++ = ' ';
                probeNumber(r, fits);
                probe("FntCharsInWidth", args, probeResult);
                *q = 0;
            }
        }
    }

    probeNote("wrap");
    for (font = 0; font <= 2; font += 2) {
        FntSetFont((FontID)font);
        for (s = 0; s < STRINGS; s++) {
            const Char *text = strings[s];
            Char *q;

            p = probeNumber(args, font);
            *p++ = ' ';
            *p++ = '"';
            shown(p, text, (Int16)StrLen(text));
            q = p + StrLen(p);
            *q++ = '"';
            for (w = 1; w < WIDTHS; w++) {
                UInt16 lines = 99, top = 99, scroll = 99, back = 99;
                Char *v;

                *q = ' ';
                probeNumber(q + 1, widths[w]);
                number("FntWordWrap", args, FntWordWrap(text, (UInt16)widths[w]));
                /* Narrower than a character, every line is empty and the
                 * scrolling calls do not come back. */
                if (widths[w] < 20)
                    continue;
                FntGetScrollValues(text, (UInt16)widths[w], (UInt16)(StrLen(text) / 2), &lines, &top);
                v = probeNumber(probeResult, lines);
                *v++ = ' ';
                probeNumber(v, top);
                probe("FntGetScrollValues half way", args, probeResult);
                /* Of the empty string it does not come back. */
                if (*text) {
                    back = 1;
                    scroll = (UInt16)StrLen(text);
                    FntWordWrapReverseNLines(text, (UInt16)widths[w], &back, &scroll);
                    v = probeNumber(probeResult, back);
                    *v++ = ' ';
                    probeNumber(v, scroll);
                    probe("FntWordWrapReverseNLines 1 from the end", args, probeResult);
                }
                *q = 0;
            }
        }
    }

    FntSetFont(stdFont);
    probeEnd();
    return 0;
}
