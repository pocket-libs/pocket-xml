/*
 * PocketXML - a small, fast, portable XML (& HTML) reader & writer in C.
 * Single header, stb-style.
 *
 * Usage:
 *     #define PX_IMPLEMENTATION       // in exactly ONE .c file
 *     #include "pocketxml.h"
 *
 * Reading:
 *     px_error err;
 *     px_doc *doc = px_parse(text, len, PX_STRICT, &err);    // or PX_HTML...
 *     const px_node *root = px_element(px_root(doc), NULL, 0); // the root element
 *     for (const px_node *c = px_child(root); c; c = px_next(c)) ...
 *     px_free(doc);
 *
 * Writing:
 *     px_writer w;
 *     px_writer_init(&w, 2, 0);                      // indent: 0 - on one line
 *     px_begin(&w, "a", 1); px_attribute(&w, "k", 1, "v", 1);
 *     px_text(&w, "x < y", 5); px_end(&w);
 *     char *xml = px_writer_finish(&w, &len);        // free() it
 *
 * Options (define before including):
 *     PX_STATIC               make every function static (single-TU use)
 *     PX_MAX_DEPTH            how deep elements may nest (default 4096)
 *     PX_NO_HTML_ENTITIES     leave out the HTML5 named entities (~50K of
 *                             tables): only XML's five & numeric ones
 *     PX_MALLOC, PX_REALLOC, PX_FREE   the allocator (default: stdlib's)
 *
 * MIT License
 * Copyright (c) 2026 Yanis Zafirópulos
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef POCKETXML_H
#define POCKETXML_H

#include <stddef.h>
#include <stdint.h>

#define PX_VERSION "0.1.0"

#ifdef PX_STATIC
#  define PX_API static
#  define PX_DEF static
#else
#  define PX_API extern
#  define PX_DEF
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum px_type {
    PX_DOCUMENT = 1,    /* the root: everything at the top level, in it      */
    PX_ELEMENT,         /* px_name: its tag - attributes, children           */
    PX_ATTRIBUTE,       /* px_name, px_value                                 */
    PX_TEXT,            /* px_value: entities resolved                       */
    PX_CDATA,           /* px_value                                          */
    PX_COMMENT,         /* px_value                                          */
    PX_PI,              /* <?name value?>                                    */
    PX_DOCTYPE          /* <!DOCTYPE value>                                  */
} px_type;

/* reading: or'ed together */
enum {
    PX_STRICT  = 0,     /* well-formed XML - or else, an error               */
    PX_LENIENT = 1,     /* XML, forgiving: unclosed or mismatched tags, a
                           stray < or &, unknown entities (kept as written),
                           attributes unquoted or without a value...         */
    PX_HTML    = 2 | 1, /* HTML: tags & attribute names lowercased, void
                           elements (<br>), ends implied (<p>, <li>, <td>...),
                           raw text (<script>, <style>), all the named
                           entities                                          */
    PX_TRIM    = 4      /* whitespace-only text: left out                    */
};

/* writing: or'ed together */
enum {
    PX_W_HTML = 1       /* void elements without an end tag, <script> &
                           <style> unescaped, never <a/> (but <a></a>)       */
};

typedef struct px_node {
    uint8_t     type;
    uint8_t     last;       /* (the last child - or attribute)               */
    uint16_t    attrs;      /* (an element: how many attributes)             */
    uint32_t    span;       /* (nodes in it, itself included)                */
    uint32_t    nlen, vlen; /* (an element: vlen is how many children)       */
    const char *name, *value;
} px_node;

typedef struct px_doc px_doc;

typedef struct px_error {
    const char *msg;    /* NULL: no error                                    */
    size_t offset, line, column;    /* (the column counts code points, from 1) */
} px_error;

/* text: len bytes (or (size_t)-1: up to the NUL) - copied (px_parse), or
 * parsed right in it (px_parse_insitu: it's changed - & text[len] must be
 * writable; error lines & columns may then be off a bit) */
PX_API px_doc *px_parse(const char *text, size_t len, unsigned flags, px_error *err);
PX_API px_doc *px_parse_insitu(char *text, size_t len, unsigned flags, px_error *err);
PX_API void    px_free(px_doc *doc);
PX_API const px_node *px_root(const px_doc *doc);
PX_API size_t  px_node_count(const px_doc *doc);

PX_API px_type px_type_of(const px_node *n);
/* NUL-terminated - NULL for a node with no such thing */
PX_API const char *px_name(const px_node *n, size_t *len);
PX_API const char *px_value(const px_node *n, size_t *len);
/* children (attributes not included): the first one - & the next */
PX_API const px_node *px_child(const px_node *n);
PX_API const px_node *px_next(const px_node *n);
PX_API size_t  px_len(const px_node *n);
/* attributes: the first one (then px_next) - or one, by name (NULL: none) */
PX_API const px_node *px_attributes(const px_node *n);
PX_API size_t  px_attribute_count(const px_node *n);
PX_API const char *px_attr(const px_node *n, const char *name, size_t len, size_t *vlen);
/* the first child element with that tag (name NULL: any) - NULL: none */
PX_API const px_node *px_element(const px_node *n, const char *name, size_t len);

typedef struct px__wopen { size_t name, len; uint8_t inline_, empty, raw; } px__wopen;

typedef struct px_writer {
    char    *buf;
    size_t   len, cap;
    int      indent;
    unsigned flags;
    int      failed;
    /* (the open elements: their names, in names) */
    char    *names;
    size_t   nlen, ncap;
    px__wopen *stack;
    size_t   depth, scap;
    int      tagOpen;   /* (<a ... still waiting for its >) */
} px_writer;

PX_API void  px_writer_init(px_writer *w, int indent, unsigned flags);
PX_API void  px_begin(px_writer *w, const char *name, size_t len);
PX_API void  px_attribute(px_writer *w, const char *name, size_t nlen, const char *value, size_t vlen);
PX_API void  px_text(px_writer *w, const char *s, size_t len);
PX_API void  px_end(px_writer *w);
/* (what would end them too early - ]]>, --> or ?> - is taken care of: a CDATA is
 * split in two; in the other ones, there's a space before the >) */
PX_API void  px_cdata(px_writer *w, const char *s, size_t len);
PX_API void  px_comment(px_writer *w, const char *s, size_t len);
PX_API void  px_pi(px_writer *w, const char *target, size_t tlen, const char *data, size_t dlen);
PX_API void  px_doctype(px_writer *w, const char *s, size_t len);
PX_API void  px_raw(px_writer *w, const char *s, size_t len);
/* a node (& everything in it) - a document: everything */
PX_API void  px_write_node(px_writer *w, const px_node *n);
/* what's been written (NUL-terminated, malloc'ed: free() it) - NULL: out of
 * memory */
PX_API char *px_writer_finish(px_writer *w, size_t *len);
PX_API void  px_writer_reset(px_writer *w);

/* s, escaped: & < > - & with quotes, " ' too (malloc'ed: free() it) */
PX_API char *px_escape(const char *s, size_t len, int quotes, size_t *outlen);
/* an entity's name (as in &name;, without & & ;) or number (#38, #x26):
 * what it stands for, as UTF-8, in out (8 bytes at least) - 0: unknown */
PX_API size_t px_entity(const char *name, size_t len, int html, char *out);

#ifdef __cplusplus
}
#endif

#endif /* POCKETXML_H */

/*============================================================================
 *
 * Implementation
 *
 *==========================================================================*/

#if defined(PX_IMPLEMENTATION) && !defined(PX__IMPLEMENTED)
#define PX__IMPLEMENTED

#include <string.h>
#include <stdlib.h>

#ifndef PX_MALLOC
#  define PX_MALLOC(n)     malloc(n)
#  define PX_REALLOC(p, n) realloc(p, n)
#  define PX_FREE(p)       free(p)
#endif
#ifndef PX_MAX_DEPTH
#  define PX_MAX_DEPTH 4096
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define PX__LIKELY(x)   __builtin_expect(!!(x), 1)
#  define PX__UNLIKELY(x) __builtin_expect(!!(x), 0)
#  define PX__INLINE      static inline __attribute__((always_inline))
#else
#  define PX__LIKELY(x)   (x)
#  define PX__UNLIKELY(x) (x)
#  define PX__INLINE      static inline
#endif

/*----------------------------------------------------------------------------
 * Entities
 *--------------------------------------------------------------------------*/

#ifndef PX_NO_HTML_ENTITIES
/* --- generated by tools/gen_tables.py: everything up to "end" --- */
#define PX__ENTITIES 2125
#define PX__ENTITY_CHUNK 256
static const char px__ent_names0[] =
    "AElig\0AMP\0Aacute\0Abreve\0Acirc\0Acy\0Afr\0Agrave\0Alpha\0Amacr\0And\0Aogon\0Aopf\0"
    "ApplyFunction\0Aring\0Ascr\0Assign\0Atilde\0Auml\0Backslash\0Barv\0Barwed\0Bcy\0Because\0"
    "Bernoullis\0Beta\0Bfr\0Bopf\0Breve\0Bscr\0Bumpeq\0CHcy\0COPY\0Cacute\0Cap\0"
    "CapitalDifferentialD\0Cayleys\0Ccaron\0Ccedil\0Ccirc\0Cconint\0Cdot\0Cedilla\0CenterDot\0Cfr\0"
    "Chi\0CircleDot\0CircleMinus\0CirclePlus\0CircleTimes\0ClockwiseContourIntegral\0"
    "CloseCurlyDoubleQuote\0CloseCurlyQuote\0Colon\0Colone\0Congruent\0Conint\0ContourIntegral\0"
    "Copf\0Coproduct\0CounterClockwiseContourIntegral\0Cross\0Cscr\0Cup\0CupCap\0DD\0DDotrahd\0"
    "DJcy\0DScy\0DZcy\0Dagger\0Darr\0Dashv\0Dcaron\0Dcy\0Del\0Delta\0Dfr\0DiacriticalAcute\0"
    "DiacriticalDot\0DiacriticalDoubleAcute\0DiacriticalGrave\0DiacriticalTilde\0Diamond\0"
    "DifferentialD\0Dopf\0Dot\0DotDot\0DotEqual\0DoubleContourIntegral\0DoubleDot\0DoubleDownArrow\0"
    "DoubleLeftArrow\0DoubleLeftRightArrow\0DoubleLeftTee\0DoubleLongLeftArrow\0"
    "DoubleLongLeftRightArrow\0DoubleLongRightArrow\0DoubleRightArrow\0DoubleRightTee\0"
    "DoubleUpArrow\0DoubleUpDownArrow\0DoubleVerticalBar\0DownArrow\0DownArrowBar\0"
    "DownArrowUpArrow\0DownBreve\0DownLeftRightVector\0DownLeftTeeVector\0DownLeftVector\0"
    "DownLeftVectorBar\0DownRightTeeVector\0DownRightVector\0DownRightVectorBar\0DownTee\0"
    "DownTeeArrow\0Downarrow\0Dscr\0Dstrok\0ENG\0ETH\0Eacute\0Ecaron\0Ecirc\0Ecy\0Edot\0Efr\0"
    "Egrave\0Element\0Emacr\0EmptySmallSquare\0EmptyVerySmallSquare\0Eogon\0Eopf\0Epsilon\0Equal\0"
    "EqualTilde\0Equilibrium\0Escr\0Esim\0Eta\0Euml\0Exists\0ExponentialE\0Fcy\0Ffr\0"
    "FilledSmallSquare\0FilledVerySmallSquare\0Fopf\0ForAll\0Fouriertrf\0Fscr\0GJcy\0GT\0Gamma\0"
    "Gammad\0Gbreve\0Gcedil\0Gcirc\0Gcy\0Gdot\0Gfr\0Gg\0Gopf\0GreaterEqual\0GreaterEqualLess\0"
    "GreaterFullEqual\0GreaterGreater\0GreaterLess\0GreaterSlantEqual\0GreaterTilde\0Gscr\0Gt\0"
    "HARDcy\0Hacek\0Hat\0Hcirc\0Hfr\0HilbertSpace\0Hopf\0HorizontalLine\0Hscr\0Hstrok\0"
    "HumpDownHump\0HumpEqual\0IEcy\0IJlig\0IOcy\0Iacute\0Icirc\0Icy\0Idot\0Ifr\0Igrave\0Im\0Imacr\0"
    "ImaginaryI\0Implies\0Int\0Integral\0Intersection\0InvisibleComma\0InvisibleTimes\0Iogon\0Iopf\0"
    "Iota\0Iscr\0Itilde\0Iukcy\0Iuml\0Jcirc\0Jcy\0Jfr\0Jopf\0Jscr\0Jsercy\0Jukcy\0KHcy\0KJcy\0"
    "Kappa\0Kcedil\0Kcy\0Kfr\0Kopf\0Kscr\0LJcy\0LT\0Lacute\0Lambda\0Lang\0Laplacetrf\0Larr\0Lcaron\0"
    "Lcedil\0Lcy\0LeftAngleBracket\0LeftArrow\0LeftArrowBar\0LeftArrowRightArrow\0LeftCeiling\0"
    "LeftDoubleBracket\0LeftDownTeeVector\0LeftDownVector\0LeftDownVectorBar\0LeftFloor\0"
    "LeftRightArrow\0LeftRightVector\0LeftTee\0LeftTeeArrow\0LeftTeeVector\0LeftTriangle\0"
    "LeftTriangleBar\0LeftTriangleEqual\0LeftUpDownVector\0LeftUpTeeVector\0LeftUpVector\0";
static const char px__ent_names1[] =
    "LeftUpVectorBar\0LeftVector\0LeftVectorBar\0Leftarrow\0Leftrightarrow\0LessEqualGreater\0"
    "LessFullEqual\0LessGreater\0LessLess\0LessSlantEqual\0LessTilde\0Lfr\0Ll\0Lleftarrow\0Lmidot\0"
    "LongLeftArrow\0LongLeftRightArrow\0LongRightArrow\0Longleftarrow\0Longleftrightarrow\0"
    "Longrightarrow\0Lopf\0LowerLeftArrow\0LowerRightArrow\0Lscr\0Lsh\0Lstrok\0Lt\0Map\0Mcy\0"
    "MediumSpace\0Mellintrf\0Mfr\0MinusPlus\0Mopf\0Mscr\0Mu\0NJcy\0Nacute\0Ncaron\0Ncedil\0Ncy\0"
    "NegativeMediumSpace\0NegativeThickSpace\0NegativeThinSpace\0NegativeVeryThinSpace\0"
    "NestedGreaterGreater\0NestedLessLess\0NewLine\0Nfr\0NoBreak\0NonBreakingSpace\0Nopf\0Not\0"
    "NotCongruent\0NotCupCap\0NotDoubleVerticalBar\0NotElement\0NotEqual\0NotEqualTilde\0NotExists\0"
    "NotGreater\0NotGreaterEqual\0NotGreaterFullEqual\0NotGreaterGreater\0NotGreaterLess\0"
    "NotGreaterSlantEqual\0NotGreaterTilde\0NotHumpDownHump\0NotHumpEqual\0NotLeftTriangle\0"
    "NotLeftTriangleBar\0NotLeftTriangleEqual\0NotLess\0NotLessEqual\0NotLessGreater\0NotLessLess\0"
    "NotLessSlantEqual\0NotLessTilde\0NotNestedGreaterGreater\0NotNestedLessLess\0NotPrecedes\0"
    "NotPrecedesEqual\0NotPrecedesSlantEqual\0NotReverseElement\0NotRightTriangle\0"
    "NotRightTriangleBar\0NotRightTriangleEqual\0NotSquareSubset\0NotSquareSubsetEqual\0"
    "NotSquareSuperset\0NotSquareSupersetEqual\0NotSubset\0NotSubsetEqual\0NotSucceeds\0"
    "NotSucceedsEqual\0NotSucceedsSlantEqual\0NotSucceedsTilde\0NotSuperset\0NotSupersetEqual\0"
    "NotTilde\0NotTildeEqual\0NotTildeFullEqual\0NotTildeTilde\0NotVerticalBar\0Nscr\0Ntilde\0Nu\0"
    "OElig\0Oacute\0Ocirc\0Ocy\0Odblac\0Ofr\0Ograve\0Omacr\0Omega\0Omicron\0Oopf\0"
    "OpenCurlyDoubleQuote\0OpenCurlyQuote\0Or\0Oscr\0Oslash\0Otilde\0Otimes\0Ouml\0OverBar\0"
    "OverBrace\0OverBracket\0OverParenthesis\0PartialD\0Pcy\0Pfr\0Phi\0Pi\0PlusMinus\0"
    "Poincareplane\0Popf\0Pr\0Precedes\0PrecedesEqual\0PrecedesSlantEqual\0PrecedesTilde\0Prime\0"
    "Product\0Proportion\0Proportional\0Pscr\0Psi\0QUOT\0Qfr\0Qopf\0Qscr\0RBarr\0REG\0Racute\0Rang\0"
    "Rarr\0Rarrtl\0Rcaron\0Rcedil\0Rcy\0Re\0ReverseElement\0ReverseEquilibrium\0"
    "ReverseUpEquilibrium\0Rfr\0Rho\0RightAngleBracket\0RightArrow\0RightArrowBar\0"
    "RightArrowLeftArrow\0RightCeiling\0RightDoubleBracket\0RightDownTeeVector\0RightDownVector\0"
    "RightDownVectorBar\0RightFloor\0RightTee\0RightTeeArrow\0RightTeeVector\0RightTriangle\0"
    "RightTriangleBar\0RightTriangleEqual\0RightUpDownVector\0RightUpTeeVector\0RightUpVector\0"
    "RightUpVectorBar\0RightVector\0RightVectorBar\0Rightarrow\0Ropf\0RoundImplies\0Rrightarrow\0"
    "Rscr\0Rsh\0RuleDelayed\0SHCHcy\0SHcy\0SOFTcy\0Sacute\0Sc\0Scaron\0Scedil\0Scirc\0Scy\0Sfr\0"
    "ShortDownArrow\0ShortLeftArrow\0ShortRightArrow\0ShortUpArrow\0Sigma\0SmallCircle\0Sopf\0Sqrt\0"
    "Square\0SquareIntersection\0SquareSubset\0SquareSubsetEqual\0SquareSuperset\0"
    "SquareSupersetEqual\0SquareUnion\0Sscr\0Star\0Sub\0Subset\0SubsetEqual\0Succeeds\0"
    "SucceedsEqual\0SucceedsSlantEqual\0SucceedsTilde\0SuchThat\0Sum\0Sup\0Superset\0SupersetEqual\0"
    "Supset\0THORN\0TRADE\0TSHcy\0TScy\0Tab\0Tau\0Tcaron\0Tcedil\0Tcy\0Tfr\0Therefore\0Theta\0"
    "ThickSpace\0ThinSpace\0Tilde\0TildeEqual\0TildeFullEqual\0TildeTilde\0";
static const char px__ent_names2[] =
    "Topf\0TripleDot\0Tscr\0Tstrok\0Uacute\0Uarr\0Uarrocir\0Ubrcy\0Ubreve\0Ucirc\0Ucy\0Udblac\0Ufr\0"
    "Ugrave\0Umacr\0UnderBar\0UnderBrace\0UnderBracket\0UnderParenthesis\0Union\0UnionPlus\0Uogon\0"
    "Uopf\0UpArrow\0UpArrowBar\0UpArrowDownArrow\0UpDownArrow\0UpEquilibrium\0UpTee\0UpTeeArrow\0"
    "Uparrow\0Updownarrow\0UpperLeftArrow\0UpperRightArrow\0Upsi\0Upsilon\0Uring\0Uscr\0Utilde\0"
    "Uuml\0VDash\0Vbar\0Vcy\0Vdash\0Vdashl\0Vee\0Verbar\0Vert\0VerticalBar\0VerticalLine\0"
    "VerticalSeparator\0VerticalTilde\0VeryThinSpace\0Vfr\0Vopf\0Vscr\0Vvdash\0Wcirc\0Wedge\0Wfr\0"
    "Wopf\0Wscr\0Xfr\0Xi\0Xopf\0Xscr\0YAcy\0YIcy\0YUcy\0Yacute\0Ycirc\0Ycy\0Yfr\0Yopf\0Yscr\0Yuml\0"
    "ZHcy\0Zacute\0Zcaron\0Zcy\0Zdot\0ZeroWidthSpace\0Zeta\0Zfr\0Zopf\0Zscr\0aacute\0abreve\0ac\0"
    "acE\0acd\0acirc\0acute\0acy\0aelig\0af\0afr\0agrave\0alefsym\0aleph\0alpha\0amacr\0amalg\0amp\0"
    "and\0andand\0andd\0andslope\0andv\0ang\0ange\0angle\0angmsd\0angmsdaa\0angmsdab\0angmsdac\0"
    "angmsdad\0angmsdae\0angmsdaf\0angmsdag\0angmsdah\0angrt\0angrtvb\0angrtvbd\0angsph\0angst\0"
    "angzarr\0aogon\0aopf\0ap\0apE\0apacir\0ape\0apid\0apos\0approx\0approxeq\0aring\0ascr\0ast\0"
    "asymp\0asympeq\0atilde\0auml\0awconint\0awint\0bNot\0backcong\0backepsilon\0backprime\0"
    "backsim\0backsimeq\0barvee\0barwed\0barwedge\0bbrk\0bbrktbrk\0bcong\0bcy\0bdquo\0becaus\0"
    "because\0bemptyv\0bepsi\0bernou\0beta\0beth\0between\0bfr\0bigcap\0bigcirc\0bigcup\0bigodot\0"
    "bigoplus\0bigotimes\0bigsqcup\0bigstar\0bigtriangledown\0bigtriangleup\0biguplus\0bigvee\0"
    "bigwedge\0bkarow\0blacklozenge\0blacksquare\0blacktriangle\0blacktriangledown\0"
    "blacktriangleleft\0blacktriangleright\0blank\0blk12\0blk14\0blk34\0block\0bne\0bnequiv\0bnot\0"
    "bopf\0bot\0bottom\0bowtie\0boxDL\0boxDR\0boxDl\0boxDr\0boxH\0boxHD\0boxHU\0boxHd\0boxHu\0"
    "boxUL\0boxUR\0boxUl\0boxUr\0boxV\0boxVH\0boxVL\0boxVR\0boxVh\0boxVl\0boxVr\0boxbox\0boxdL\0"
    "boxdR\0boxdl\0boxdr\0boxh\0boxhD\0boxhU\0boxhd\0boxhu\0boxminus\0boxplus\0boxtimes\0boxuL\0"
    "boxuR\0boxul\0boxur\0boxv\0boxvH\0boxvL\0boxvR\0boxvh\0boxvl\0boxvr\0bprime\0breve\0brvbar\0"
    "bscr\0bsemi\0bsim\0bsime\0bsol\0bsolb\0bsolhsub\0bull\0";
static const char px__ent_names3[] =
    "bullet\0bump\0bumpE\0bumpe\0bumpeq\0cacute\0cap\0capand\0capbrcup\0capcap\0capcup\0capdot\0"
    "caps\0caret\0caron\0ccaps\0ccaron\0ccedil\0ccirc\0ccups\0ccupssm\0cdot\0cedil\0cemptyv\0cent\0"
    "centerdot\0cfr\0chcy\0check\0checkmark\0chi\0cir\0cirE\0circ\0circeq\0circlearrowleft\0"
    "circlearrowright\0circledR\0circledS\0circledast\0circledcirc\0circleddash\0cire\0cirfnint\0"
    "cirmid\0cirscir\0clubs\0clubsuit\0colon\0colone\0coloneq\0comma\0commat\0comp\0compfn\0"
    "complement\0complexes\0cong\0congdot\0conint\0copf\0coprod\0copy\0copysr\0crarr\0cross\0cscr\0"
    "csub\0csube\0csup\0csupe\0ctdot\0cudarrl\0cudarrr\0cuepr\0cuesc\0cularr\0cularrp\0cup\0"
    "cupbrcap\0cupcap\0cupcup\0cupdot\0cupor\0cups\0curarr\0curarrm\0curlyeqprec\0curlyeqsucc\0"
    "curlyvee\0curlywedge\0curren\0curvearrowleft\0curvearrowright\0cuvee\0cuwed\0cwconint\0cwint\0"
    "cylcty\0dArr\0dHar\0dagger\0daleth\0darr\0dash\0dashv\0dbkarow\0dblac\0dcaron\0dcy\0dd\0"
    "ddagger\0ddarr\0ddotseq\0deg\0delta\0demptyv\0dfisht\0dfr\0dharl\0dharr\0diam\0diamond\0"
    "diamondsuit\0diams\0die\0digamma\0disin\0div\0divide\0divideontimes\0divonx\0djcy\0dlcorn\0"
    "dlcrop\0dollar\0dopf\0dot\0doteq\0doteqdot\0dotminus\0dotplus\0dotsquare\0doublebarwedge\0"
    "downarrow\0downdownarrows\0downharpoonleft\0downharpoonright\0drbkarow\0drcorn\0drcrop\0dscr\0"
    "dscy\0dsol\0dstrok\0dtdot\0dtri\0dtrif\0duarr\0duhar\0dwangle\0dzcy\0dzigrarr\0eDDot\0eDot\0"
    "eacute\0easter\0ecaron\0ecir\0ecirc\0ecolon\0ecy\0edot\0ee\0efDot\0efr\0eg\0egrave\0egs\0"
    "egsdot\0el\0elinters\0ell\0els\0elsdot\0emacr\0empty\0emptyset\0emptyv\0emsp\0emsp13\0emsp14\0"
    "eng\0ensp\0eogon\0eopf\0epar\0eparsl\0eplus\0epsi\0epsilon\0epsiv\0eqcirc\0eqcolon\0eqsim\0"
    "eqslantgtr\0eqslantless\0equals\0equest\0equiv\0equivDD\0eqvparsl\0erDot\0erarr\0escr\0esdot\0"
    "esim\0eta\0eth\0euml\0euro\0excl\0exist\0expectation\0exponentiale\0fallingdotseq\0fcy\0"
    "female\0ffilig\0fflig\0ffllig\0ffr\0filig\0fjlig\0flat\0fllig\0fltns\0fnof\0fopf\0forall\0"
    "fork\0forkv\0fpartint\0frac12\0frac13\0frac14\0frac15\0frac16\0frac18\0frac23\0frac25\0frac34\0"
    "frac35\0frac38\0frac45\0frac56\0";
static const char px__ent_names4[] =
    "frac58\0frac78\0frasl\0frown\0fscr\0gE\0gEl\0gacute\0gamma\0gammad\0gap\0gbreve\0gcirc\0gcy\0"
    "gdot\0ge\0gel\0geq\0geqq\0geqslant\0ges\0gescc\0gesdot\0gesdoto\0gesdotol\0gesl\0gesles\0gfr\0"
    "gg\0ggg\0gimel\0gjcy\0gl\0glE\0gla\0glj\0gnE\0gnap\0gnapprox\0gne\0gneq\0gneqq\0gnsim\0gopf\0"
    "grave\0gscr\0gsim\0gsime\0gsiml\0gt\0gtcc\0gtcir\0gtdot\0gtlPar\0gtquest\0gtrapprox\0gtrarr\0"
    "gtrdot\0gtreqless\0gtreqqless\0gtrless\0gtrsim\0gvertneqq\0gvnE\0hArr\0hairsp\0half\0hamilt\0"
    "hardcy\0harr\0harrcir\0harrw\0hbar\0hcirc\0hearts\0heartsuit\0hellip\0hercon\0hfr\0hksearow\0"
    "hkswarow\0hoarr\0homtht\0hookleftarrow\0hookrightarrow\0hopf\0horbar\0hscr\0hslash\0hstrok\0"
    "hybull\0hyphen\0iacute\0ic\0icirc\0icy\0iecy\0iexcl\0iff\0ifr\0igrave\0ii\0iiiint\0iiint\0"
    "iinfin\0iiota\0ijlig\0imacr\0image\0imagline\0imagpart\0imath\0imof\0imped\0in\0incare\0infin\0"
    "infintie\0inodot\0int\0intcal\0integers\0intercal\0intlarhk\0intprod\0iocy\0iogon\0iopf\0iota\0"
    "iprod\0iquest\0iscr\0isin\0isinE\0isindot\0isins\0isinsv\0isinv\0it\0itilde\0iukcy\0iuml\0"
    "jcirc\0jcy\0jfr\0jmath\0jopf\0jscr\0jsercy\0jukcy\0kappa\0kappav\0kcedil\0kcy\0kfr\0kgreen\0"
    "khcy\0kjcy\0kopf\0kscr\0lAarr\0lArr\0lAtail\0lBarr\0lE\0lEg\0lHar\0lacute\0laemptyv\0lagran\0"
    "lambda\0lang\0langd\0langle\0lap\0laquo\0larr\0larrb\0larrbfs\0larrfs\0larrhk\0larrlp\0larrpl\0"
    "larrsim\0larrtl\0lat\0latail\0late\0lates\0lbarr\0lbbrk\0lbrace\0lbrack\0lbrke\0lbrksld\0"
    "lbrkslu\0lcaron\0lcedil\0lceil\0lcub\0lcy\0ldca\0ldquo\0ldquor\0ldrdhar\0ldrushar\0ldsh\0le\0"
    "leftarrow\0leftarrowtail\0leftharpoondown\0leftharpoonup\0leftleftarrows\0leftrightarrow\0"
    "leftrightarrows\0leftrightharpoons\0leftrightsquigarrow\0leftthreetimes\0leg\0leq\0leqq\0"
    "leqslant\0les\0lescc\0lesdot\0lesdoto\0lesdotor\0lesg\0lesges\0lessapprox\0lessdot\0lesseqgtr\0"
    "lesseqqgtr\0lessgtr\0lesssim\0lfisht\0lfloor\0lfr\0lg\0lgE\0lhard\0lharu\0lharul\0lhblk\0ljcy\0"
    "ll\0llarr\0llcorner\0llhard\0lltri\0lmidot\0lmoust\0lmoustache\0lnE\0lnap\0lnapprox\0";
static const char px__ent_names5[] =
    "lne\0lneq\0lneqq\0lnsim\0loang\0loarr\0lobrk\0longleftarrow\0longleftrightarrow\0longmapsto\0"
    "longrightarrow\0looparrowleft\0looparrowright\0lopar\0lopf\0loplus\0lotimes\0lowast\0lowbar\0"
    "loz\0lozenge\0lozf\0lpar\0lparlt\0lrarr\0lrcorner\0lrhar\0lrhard\0lrm\0lrtri\0lsaquo\0lscr\0"
    "lsh\0lsim\0lsime\0lsimg\0lsqb\0lsquo\0lsquor\0lstrok\0lt\0ltcc\0ltcir\0ltdot\0lthree\0ltimes\0"
    "ltlarr\0ltquest\0ltrPar\0ltri\0ltrie\0ltrif\0lurdshar\0luruhar\0lvertneqq\0lvnE\0mDDot\0macr\0"
    "male\0malt\0maltese\0map\0mapsto\0mapstodown\0mapstoleft\0mapstoup\0marker\0mcomma\0mcy\0"
    "mdash\0measuredangle\0mfr\0mho\0micro\0mid\0midast\0midcir\0middot\0minus\0minusb\0minusd\0"
    "minusdu\0mlcp\0mldr\0mnplus\0models\0mopf\0mp\0mscr\0mstpos\0mu\0multimap\0mumap\0nGg\0nGt\0"
    "nGtv\0nLeftarrow\0nLeftrightarrow\0nLl\0nLt\0nLtv\0nRightarrow\0nVDash\0nVdash\0nabla\0nacute\0"
    "nang\0nap\0napE\0napid\0napos\0napprox\0natur\0natural\0naturals\0nbsp\0nbump\0nbumpe\0ncap\0"
    "ncaron\0ncedil\0ncong\0ncongdot\0ncup\0ncy\0ndash\0ne\0neArr\0nearhk\0nearr\0nearrow\0nedot\0"
    "nequiv\0nesear\0nesim\0nexist\0nexists\0nfr\0ngE\0nge\0ngeq\0ngeqq\0ngeqslant\0nges\0ngsim\0"
    "ngt\0ngtr\0nhArr\0nharr\0nhpar\0ni\0nis\0nisd\0niv\0njcy\0nlArr\0nlE\0nlarr\0nldr\0nle\0"
    "nleftarrow\0nleftrightarrow\0nleq\0nleqq\0nleqslant\0nles\0nless\0nlsim\0nlt\0nltri\0nltrie\0"
    "nmid\0nopf\0not\0notin\0notinE\0notindot\0notinva\0notinvb\0notinvc\0notni\0notniva\0notnivb\0"
    "notnivc\0npar\0nparallel\0nparsl\0npart\0npolint\0npr\0nprcue\0npre\0nprec\0npreceq\0nrArr\0"
    "nrarr\0nrarrc\0nrarrw\0nrightarrow\0nrtri\0nrtrie\0nsc\0nsccue\0nsce\0nscr\0nshortmid\0"
    "nshortparallel\0nsim\0nsime\0nsimeq\0nsmid\0nspar\0nsqsube\0nsqsupe\0nsub\0nsubE\0nsube\0"
    "nsubset\0nsubseteq\0nsubseteqq\0nsucc\0nsucceq\0nsup\0nsupE\0nsupe\0nsupset\0nsupseteq\0"
    "nsupseteqq\0ntgl\0ntilde\0ntlg\0ntriangleleft\0ntrianglelefteq\0ntriangleright\0"
    "ntrianglerighteq\0nu\0num\0numero\0numsp\0nvDash\0nvHarr\0nvap\0nvdash\0nvge\0nvgt\0nvinfin\0"
    "nvlArr\0nvle\0nvlt\0nvltrie\0nvrArr\0nvrtrie\0nvsim\0nwArr\0nwarhk\0nwarr\0";
static const char px__ent_names6[] =
    "nwarrow\0nwnear\0oS\0oacute\0oast\0ocir\0ocirc\0ocy\0odash\0odblac\0odiv\0odot\0odsold\0oelig\0"
    "ofcir\0ofr\0ogon\0ograve\0ogt\0ohbar\0ohm\0oint\0olarr\0olcir\0olcross\0oline\0olt\0omacr\0"
    "omega\0omicron\0omid\0ominus\0oopf\0opar\0operp\0oplus\0or\0orarr\0ord\0order\0orderof\0ordf\0"
    "ordm\0origof\0oror\0orslope\0orv\0oscr\0oslash\0osol\0otilde\0otimes\0otimesas\0ouml\0ovbar\0"
    "par\0para\0parallel\0parsim\0parsl\0part\0pcy\0percnt\0period\0permil\0perp\0pertenk\0pfr\0"
    "phi\0phiv\0phmmat\0phone\0pi\0pitchfork\0piv\0planck\0planckh\0plankv\0plus\0plusacir\0plusb\0"
    "pluscir\0plusdo\0plusdu\0pluse\0plusmn\0plussim\0plustwo\0pm\0pointint\0popf\0pound\0pr\0prE\0"
    "prap\0prcue\0pre\0prec\0precapprox\0preccurlyeq\0preceq\0precnapprox\0precneqq\0precnsim\0"
    "precsim\0prime\0primes\0prnE\0prnap\0prnsim\0prod\0profalar\0profline\0profsurf\0prop\0propto\0"
    "prsim\0prurel\0pscr\0psi\0puncsp\0qfr\0qint\0qopf\0qprime\0qscr\0quaternions\0quatint\0quest\0"
    "questeq\0quot\0rAarr\0rArr\0rAtail\0rBarr\0rHar\0race\0racute\0radic\0raemptyv\0rang\0rangd\0"
    "range\0rangle\0raquo\0rarr\0rarrap\0rarrb\0rarrbfs\0rarrc\0rarrfs\0rarrhk\0rarrlp\0rarrpl\0"
    "rarrsim\0rarrtl\0rarrw\0ratail\0ratio\0rationals\0rbarr\0rbbrk\0rbrace\0rbrack\0rbrke\0"
    "rbrksld\0rbrkslu\0rcaron\0rcedil\0rceil\0rcub\0rcy\0rdca\0rdldhar\0rdquo\0rdquor\0rdsh\0real\0"
    "realine\0realpart\0reals\0rect\0reg\0rfisht\0rfloor\0rfr\0rhard\0rharu\0rharul\0rho\0rhov\0"
    "rightarrow\0rightarrowtail\0rightharpoondown\0rightharpoonup\0rightleftarrows\0"
    "rightleftharpoons\0rightrightarrows\0rightsquigarrow\0rightthreetimes\0ring\0risingdotseq\0"
    "rlarr\0rlhar\0rlm\0rmoust\0rmoustache\0rnmid\0roang\0roarr\0robrk\0ropar\0ropf\0roplus\0"
    "rotimes\0rpar\0rpargt\0rppolint\0rrarr\0rsaquo\0rscr\0rsh\0rsqb\0rsquo\0rsquor\0rthree\0"
    "rtimes\0rtri\0rtrie\0rtrif\0rtriltri\0ruluhar\0rx\0sacute\0sbquo\0sc\0scE\0scap\0scaron\0"
    "sccue\0sce\0scedil\0scirc\0scnE\0scnap\0scnsim\0scpolint\0scsim\0scy\0sdot\0sdotb\0sdote\0"
    "seArr\0searhk\0searr\0searrow\0";
static const char px__ent_names7[] =
    "sect\0semi\0seswar\0setminus\0setmn\0sext\0sfr\0sfrown\0sharp\0shchcy\0shcy\0shortmid\0"
    "shortparallel\0shy\0sigma\0sigmaf\0sigmav\0sim\0simdot\0sime\0simeq\0simg\0simgE\0siml\0simlE\0"
    "simne\0simplus\0simrarr\0slarr\0smallsetminus\0smashp\0smeparsl\0smid\0smile\0smt\0smte\0"
    "smtes\0softcy\0sol\0solb\0solbar\0sopf\0spades\0spadesuit\0spar\0sqcap\0sqcaps\0sqcup\0sqcups\0"
    "sqsub\0sqsube\0sqsubset\0sqsubseteq\0sqsup\0sqsupe\0sqsupset\0sqsupseteq\0squ\0square\0squarf\0"
    "squf\0srarr\0sscr\0ssetmn\0ssmile\0sstarf\0star\0starf\0straightepsilon\0straightphi\0strns\0"
    "sub\0subE\0subdot\0sube\0subedot\0submult\0subnE\0subne\0subplus\0subrarr\0subset\0subseteq\0"
    "subseteqq\0subsetneq\0subsetneqq\0subsim\0subsub\0subsup\0succ\0succapprox\0succcurlyeq\0"
    "succeq\0succnapprox\0succneqq\0succnsim\0succsim\0sum\0sung\0sup\0sup1\0sup2\0sup3\0supE\0"
    "supdot\0supdsub\0supe\0supedot\0suphsol\0suphsub\0suplarr\0supmult\0supnE\0supne\0supplus\0"
    "supset\0supseteq\0supseteqq\0supsetneq\0supsetneqq\0supsim\0supsub\0supsup\0swArr\0swarhk\0"
    "swarr\0swarrow\0swnwar\0szlig\0target\0tau\0tbrk\0tcaron\0tcedil\0tcy\0tdot\0telrec\0tfr\0"
    "there4\0therefore\0theta\0thetasym\0thetav\0thickapprox\0thicksim\0thinsp\0thkap\0thksim\0"
    "thorn\0tilde\0times\0timesb\0timesbar\0timesd\0tint\0toea\0top\0topbot\0topcir\0topf\0topfork\0"
    "tosa\0tprime\0trade\0triangle\0triangledown\0triangleleft\0trianglelefteq\0triangleq\0"
    "triangleright\0trianglerighteq\0tridot\0trie\0triminus\0triplus\0trisb\0tritime\0trpezium\0"
    "tscr\0tscy\0tshcy\0tstrok\0twixt\0twoheadleftarrow\0twoheadrightarrow\0uArr\0uHar\0uacute\0"
    "uarr\0ubrcy\0ubreve\0ucirc\0ucy\0udarr\0udblac\0udhar\0ufisht\0ufr\0ugrave\0uharl\0uharr\0"
    "uhblk\0ulcorn\0ulcorner\0ulcrop\0ultri\0umacr\0uml\0uogon\0uopf\0uparrow\0updownarrow\0"
    "upharpoonleft\0upharpoonright\0uplus\0upsi\0upsih\0upsilon\0upuparrows\0urcorn\0urcorner\0"
    "urcrop\0uring\0urtri\0uscr\0utdot\0utilde\0utri\0utrif\0uuarr\0uuml\0uwangle\0vArr\0vBar\0"
    "vBarv\0vDash\0vangrt\0varepsilon\0varkappa\0varnothing\0varphi\0varpi\0varpropto\0varr\0"
    "varrho\0varsigma\0varsubsetneq\0varsubsetneqq\0varsupsetneq\0varsupsetneqq\0vartheta\0"
    "vartriangleleft\0vartriangleright\0vcy\0vdash\0vee\0";
static const char px__ent_names8[] =
    "veebar\0veeeq\0vellip\0verbar\0vert\0vfr\0vltri\0vnsub\0vnsup\0vopf\0vprop\0vrtri\0vscr\0"
    "vsubnE\0vsubne\0vsupnE\0vsupne\0vzigzag\0wcirc\0wedbar\0wedge\0wedgeq\0weierp\0wfr\0wopf\0wp\0"
    "wr\0wreath\0wscr\0xcap\0xcirc\0xcup\0xdtri\0xfr\0xhArr\0xharr\0xi\0xlArr\0xlarr\0xmap\0xnis\0"
    "xodot\0xopf\0xoplus\0xotime\0xrArr\0xrarr\0xscr\0xsqcup\0xuplus\0xutri\0xvee\0xwedge\0yacute\0"
    "yacy\0ycirc\0ycy\0yen\0yfr\0yicy\0yopf\0yscr\0yucy\0yuml\0zacute\0zcaron\0zcy\0zdot\0zeetrf\0"
    "zeta\0zfr\0zhcy\0zigrarr\0zopf\0zscr\0zwj\0zwnj\0";
static const char *const px__ent_names[9] = {
    px__ent_names0, px__ent_names1, px__ent_names2, px__ent_names3, px__ent_names4, px__ent_names5, px__ent_names6, px__ent_names7, px__ent_names8
};
static const uint16_t px__ent_off[2125] = {
    0, 6, 10, 17, 24, 30, 34, 38, 45, 51, 57, 61,
    67, 72, 86, 92, 97, 104, 111, 116, 126, 131, 138, 142,
    150, 161, 166, 170, 175, 181, 186, 193, 198, 203, 210, 214,
    235, 243, 250, 257, 263, 271, 276, 284, 294, 298, 302, 312,
    324, 335, 347, 372, 394, 410, 416, 423, 433, 440, 456, 461,
    471, 503, 509, 514, 518, 525, 528, 537, 542, 547, 552, 559,
    564, 570, 577, 581, 585, 591, 595, 612, 627, 650, 667, 684,
    692, 706, 711, 715, 722, 731, 753, 763, 779, 795, 816, 830,
    850, 875, 896, 913, 928, 942, 960, 978, 988, 1001, 1018, 1028,
    1048, 1066, 1081, 1099, 1118, 1134, 1153, 1161, 1174, 1184, 1189, 1196,
    1200, 1204, 1211, 1218, 1224, 1228, 1233, 1237, 1244, 1252, 1258, 1275,
    1296, 1302, 1307, 1315, 1321, 1332, 1344, 1349, 1354, 1358, 1363, 1370,
    1383, 1387, 1391, 1409, 1431, 1436, 1443, 1454, 1459, 1464, 1467, 1473,
    1480, 1487, 1494, 1500, 1504, 1509, 1513, 1516, 1521, 1534, 1551, 1568,
    1583, 1595, 1613, 1626, 1631, 1634, 1641, 1647, 1651, 1657, 1661, 1674,
    1679, 1694, 1699, 1706, 1719, 1729, 1734, 1740, 1745, 1752, 1758, 1762,
    1767, 1771, 1778, 1781, 1787, 1798, 1806, 1810, 1819, 1832, 1847, 1862,
    1868, 1873, 1878, 1883, 1890, 1896, 1901, 1907, 1911, 1915, 1920, 1925,
    1932, 1938, 1943, 1948, 1954, 1961, 1965, 1969, 1974, 1979, 1984, 1987,
    1994, 2001, 2006, 2017, 2022, 2029, 2036, 2040, 2057, 2067, 2080, 2100,
    2112, 2130, 2148, 2163, 2181, 2191, 2206, 2222, 2230, 2243, 2257, 2270,
    2286, 2304, 2321, 2337, 0, 16, 27, 41, 51, 66, 83, 97,
    109, 118, 133, 143, 147, 150, 161, 168, 182, 201, 216, 230,
    249, 264, 269, 284, 300, 305, 309, 316, 319, 323, 327, 339,
    349, 353, 363, 368, 373, 376, 381, 388, 395, 402, 406, 426,
    445, 463, 485, 506, 521, 529, 533, 541, 558, 563, 567, 580,
    590, 611, 622, 631, 645, 655, 666, 682, 702, 720, 735, 756,
    772, 788, 801, 817, 836, 857, 865, 878, 893, 905, 923, 936,
    960, 978, 990, 1007, 1029, 1047, 1064, 1084, 1106, 1122, 1143, 1161,
    1184, 1194, 1209, 1221, 1238, 1260, 1277, 1289, 1306, 1315, 1329, 1347,
    1361, 1376, 1381, 1388, 1391, 1397, 1404, 1410, 1414, 1421, 1425, 1432,
    1438, 1444, 1452, 1457, 1478, 1493, 1496, 1501, 1508, 1515, 1522, 1527,
    1535, 1545, 1557, 1573, 1582, 1586, 1590, 1594, 1597, 1607, 1621, 1626,
    1629, 1638, 1652, 1671, 1685, 1691, 1699, 1710, 1723, 1728, 1732, 1737,
    1741, 1746, 1751, 1757, 1761, 1768, 1773, 1778, 1785, 1792, 1799, 1803,
    1806, 1821, 1840, 1861, 1865, 1869, 1887, 1898, 1912, 1932, 1945, 1964,
    1983, 1999, 2018, 2029, 2038, 2052, 2067, 2081, 2098, 2117, 2135, 2152,
    2166, 2183, 2195, 2210, 2221, 2226, 2239, 2251, 2256, 2260, 2272, 2279,
    2284, 2291, 2298, 2301, 2308, 2315, 2321, 2325, 2329, 2344, 2359, 2375,
    2388, 2394, 2406, 2411, 2416, 2423, 2442, 2455, 2473, 2488, 2508, 2520,
    2525, 2530, 2534, 2541, 2553, 2562, 2576, 2595, 2609, 2618, 2622, 2626,
    2635, 2649, 2656, 2662, 2668, 2674, 2679, 2683, 2687, 2694, 2701, 2705,
    2709, 2719, 2725, 2736, 2746, 2752, 2763, 2778, 0, 5, 15, 20,
    27, 34, 39, 48, 54, 61, 67, 71, 78, 82, 89, 95,
    104, 115, 128, 145, 151, 161, 167, 172, 180, 191, 208, 220,
    234, 240, 251, 259, 271, 286, 302, 307, 315, 321, 326, 333,
    338, 344, 349, 353, 359, 366, 370, 377, 382, 394, 407, 425,
    439, 453, 457, 462, 467, 474, 480, 486, 490, 495, 500, 504,
    507, 512, 517, 522, 527, 532, 539, 545, 549, 553, 558, 563,
    568, 573, 580, 587, 591, 596, 611, 616, 620, 625, 630, 637,
    644, 647, 651, 655, 661, 667, 671, 677, 680, 684, 691, 699,
    705, 711, 717, 723, 727, 731, 738, 743, 752, 757, 761, 766,
    772, 779, 788, 797, 806, 815, 824, 833, 842, 851, 857, 865,
    874, 881, 887, 895, 901, 906, 909, 913, 920, 924, 929, 934,
    941, 950, 956, 961, 965, 971, 979, 986, 991, 1000, 1006, 1011,
    1020, 1032, 1042, 1050, 1060, 1067, 1074, 1083, 1088, 1097, 1103, 1107,
    1113, 1120, 1128, 1136, 1142, 1149, 1154, 1159, 1167, 1171, 1178, 1186,
    1193, 1201, 1210, 1220, 1229, 1237, 1253, 1267, 1276, 1283, 1292, 1299,
    1312, 1324, 1338, 1356, 1374, 1393, 1399, 1405, 1411, 1417, 1423, 1427,
    1435, 1440, 1445, 1449, 1456, 1463, 1469, 1475, 1481, 1487, 1492, 1498,
    1504, 1510, 1516, 1522, 1528, 1534, 1540, 1545, 1551, 1557, 1563, 1569,
    1575, 1581, 1588, 1594, 1600, 1606, 1612, 1617, 1623, 1629, 1635, 1641,
    1650, 1658, 1667, 1673, 1679, 1685, 1691, 1696, 1702, 1708, 1714, 1720,
    1726, 1732, 1739, 1745, 1752, 1757, 1763, 1768, 1774, 1779, 1785, 1794,
    0, 7, 12, 18, 24, 31, 38, 42, 49, 58, 65, 72,
    79, 84, 90, 96, 102, 109, 116, 122, 128, 136, 141, 147,
    155, 160, 170, 174, 179, 185, 195, 199, 203, 208, 213, 220,
    236, 253, 262, 271, 282, 294, 306, 311, 320, 327, 335, 341,
    350, 356, 363, 371, 377, 384, 389, 396, 407, 417, 422, 430,
    437, 442, 449, 454, 461, 467, 473, 478, 483, 489, 494, 500,
    506, 514, 522, 528, 534, 541, 549, 553, 562, 569, 576, 583,
    589, 594, 601, 609, 621, 633, 642, 653, 660, 675, 691, 697,
    703, 712, 718, 725, 730, 735, 742, 749, 754, 759, 765, 773,
    779, 786, 790, 793, 801, 807, 815, 819, 825, 833, 840, 844,
    850, 856, 861, 869, 881, 887, 891, 899, 905, 909, 916, 930,
    937, 942, 949, 956, 963, 968, 972, 978, 987, 996, 1004, 1014,
    1029, 1039, 1054, 1070, 1087, 1096, 1103, 1110, 1115, 1120, 1125, 1132,
    1138, 1143, 1149, 1155, 1161, 1169, 1174, 1183, 1189, 1194, 1201, 1208,
    1215, 1220, 1226, 1233, 1237, 1242, 1245, 1251, 1255, 1258, 1265, 1269,
    1276, 1279, 1288, 1292, 1296, 1303, 1309, 1315, 1324, 1331, 1336, 1343,
    1350, 1354, 1359, 1365, 1370, 1375, 1382, 1388, 1393, 1401, 1407, 1414,
    1422, 1428, 1439, 1451, 1458, 1465, 1471, 1479, 1488, 1494, 1500, 1505,
    1511, 1516, 1520, 1524, 1529, 1534, 1539, 1545, 1557, 1570, 1584, 1588,
    1595, 1602, 1608, 1615, 1619, 1625, 1631, 1636, 1642, 1648, 1653, 1658,
    1665, 1670, 1676, 1685, 1692, 1699, 1706, 1713, 1720, 1727, 1734, 1741,
    1748, 1755, 1762, 1769, 0, 7, 14, 20, 26, 31, 34, 38,
    45, 51, 58, 62, 69, 75, 79, 84, 87, 91, 95, 100,
    109, 113, 119, 126, 134, 143, 148, 155, 159, 162, 166, 172,
    177, 180, 184, 188, 192, 196, 201, 210, 214, 219, 225, 231,
    236, 242, 247, 252, 258, 264, 267, 272, 278, 284, 291, 299,
    309, 316, 323, 333, 344, 352, 359, 369, 374, 379, 386, 391,
    398, 405, 410, 418, 424, 429, 435, 442, 452, 459, 466, 470,
    479, 488, 494, 501, 515, 530, 535, 542, 547, 554, 561, 568,
    575, 582, 585, 591, 595, 600, 606, 610, 614, 621, 624, 631,
    637, 644, 650, 656, 662, 668, 677, 686, 692, 697, 703, 706,
    713, 719, 728, 735, 739, 746, 755, 764, 773, 781, 786, 792,
    797, 802, 808, 815, 820, 825, 831, 839, 845, 852, 858, 861,
    868, 874, 879, 885, 889, 893, 899, 904, 909, 916, 922, 928,
    935, 942, 946, 950, 957, 962, 967, 972, 977, 983, 988, 995,
    1001, 1004, 1008, 1013, 1020, 1029, 1036, 1043, 1048, 1054, 1061, 1065,
    1071, 1076, 1082, 1090, 1097, 1104, 1111, 1118, 1126, 1133, 1137, 1144,
    1149, 1155, 1161, 1167, 1174, 1181, 1187, 1195, 1203, 1210, 1217, 1223,
    1228, 1232, 1237, 1243, 1250, 1258, 1267, 1272, 1275, 1285, 1299, 1315,
    1329, 1344, 1359, 1375, 1393, 1413, 1428, 1432, 1436, 1441, 1450, 1454,
    1460, 1467, 1475, 1484, 1489, 1496, 1507, 1515, 1525, 1536, 1544, 1552,
    1559, 1566, 1570, 1573, 1577, 1583, 1589, 1596, 1602, 1607, 1610, 1616,
    1625, 1632, 1638, 1645, 1652, 1663, 1667, 1672, 0, 4, 9, 15,
    21, 27, 33, 39, 53, 72, 83, 98, 112, 127, 133, 138,
    145, 153, 160, 167, 171, 179, 184, 189, 196, 202, 211, 217,
    224, 228, 234, 241, 246, 250, 255, 261, 267, 272, 278, 285,
    292, 295, 300, 306, 312, 319, 326, 333, 341, 348, 353, 359,
    365, 374, 382, 392, 397, 403, 408, 413, 418, 426, 430, 437,
    448, 459, 468, 475, 482, 486, 492, 506, 510, 514, 520, 524,
    531, 538, 545, 551, 558, 565, 573, 578, 583, 590, 597, 602,
    605, 610, 617, 620, 629, 635, 639, 643, 648, 659, 675, 679,
    683, 688, 700, 707, 714, 720, 727, 732, 736, 741, 747, 753,
    761, 767, 775, 784, 789, 795, 802, 807, 814, 821, 827, 836,
    841, 845, 851, 854, 860, 867, 873, 881, 887, 894, 901, 907,
    914, 922, 926, 930, 934, 939, 945, 955, 960, 966, 970, 975,
    981, 987, 993, 996, 1000, 1005, 1009, 1014, 1020, 1024, 1030, 1035,
    1039, 1050, 1066, 1071, 1077, 1087, 1092, 1098, 1104, 1108, 1114, 1121,
    1126, 1131, 1135, 1141, 1148, 1157, 1165, 1173, 1181, 1187, 1195, 1203,
    1211, 1216, 1226, 1233, 1239, 1247, 1251, 1258, 1263, 1269, 1277, 1283,
    1289, 1296, 1303, 1315, 1321, 1328, 1332, 1339, 1344, 1349, 1359, 1374,
    1379, 1385, 1392, 1398, 1404, 1412, 1420, 1425, 1431, 1437, 1445, 1455,
    1466, 1472, 1480, 1485, 1491, 1497, 1505, 1515, 1526, 1531, 1538, 1543,
    1557, 1573, 1588, 1605, 1608, 1612, 1619, 1625, 1632, 1639, 1644, 1651,
    1656, 1661, 1669, 1676, 1681, 1686, 1694, 1701, 1709, 1715, 1721, 1728,
    0, 8, 15, 18, 25, 30, 35, 41, 45, 51, 58, 63,
    68, 75, 81, 87, 91, 96, 103, 107, 113, 117, 122, 128,
    134, 142, 148, 152, 158, 164, 172, 177, 184, 189, 194, 200,
    206, 209, 215, 219, 225, 233, 238, 243, 250, 255, 263, 267,
    272, 279, 284, 291, 298, 307, 312, 318, 322, 327, 336, 343,
    349, 354, 358, 365, 372, 379, 384, 392, 396, 400, 405, 412,
    418, 421, 431, 435, 442, 450, 457, 462, 471, 477, 485, 492,
    499, 505, 512, 520, 528, 531, 540, 545, 551, 554, 558, 563,
    569, 573, 578, 589, 601, 608, 620, 629, 638, 646, 652, 659,
    664, 670, 677, 682, 691, 700, 709, 714, 721, 727, 734, 739,
    743, 750, 754, 759, 764, 771, 776, 788, 796, 802, 810, 815,
    821, 826, 833, 839, 844, 849, 856, 862, 871, 876, 882, 888,
    895, 901, 906, 913, 919, 927, 933, 940, 947, 954, 961, 969,
    976, 982, 989, 995, 1005, 1011, 1017, 1024, 1031, 1037, 1045, 1053,
    1060, 1067, 1073, 1078, 1082, 1087, 1095, 1101, 1108, 1113, 1118, 1126,
    1135, 1141, 1146, 1150, 1157, 1164, 1168, 1174, 1180, 1187, 1191, 1196,
    1207, 1222, 1239, 1254, 1270, 1288, 1305, 1321, 1337, 1342, 1355, 1361,
    1367, 1371, 1378, 1389, 1395, 1401, 1407, 1413, 1419, 1424, 1431, 1439,
    1444, 1451, 1460, 1466, 1473, 1478, 1482, 1487, 1493, 1500, 1507, 1514,
    1519, 1525, 1531, 1540, 1548, 1551, 1558, 1564, 1567, 1571, 1576, 1583,
    1589, 1593, 1600, 1606, 1611, 1617, 1624, 1633, 1639, 1643, 1648, 1654,
    1660, 1666, 1673, 1679, 0, 5, 10, 17, 26, 32, 37, 41,
    48, 54, 61, 66, 75, 89, 93, 99, 106, 113, 117, 124,
    129, 135, 140, 146, 151, 157, 163, 171, 179, 185, 199, 206,
    215, 220, 226, 230, 235, 241, 248, 252, 257, 264, 269, 276,
    286, 291, 297, 304, 310, 317, 323, 330, 339, 350, 356, 363,
    372, 383, 387, 394, 401, 406, 412, 417, 424, 431, 438, 443,
    449, 465, 477, 483, 487, 492, 499, 504, 512, 520, 526, 532,
    540, 548, 555, 564, 574, 584, 595, 602, 609, 616, 621, 632,
    644, 651, 663, 672, 681, 689, 693, 698, 702, 707, 712, 717,
    722, 729, 737, 742, 750, 758, 766, 774, 782, 788, 794, 802,
    809, 818, 828, 838, 849, 856, 863, 870, 876, 883, 889, 897,
    904, 910, 917, 921, 926, 933, 940, 944, 949, 956, 960, 967,
    977, 983, 992, 999, 1011, 1020, 1027, 1033, 1040, 1046, 1052, 1058,
    1065, 1074, 1081, 1086, 1091, 1095, 1102, 1109, 1114, 1122, 1127, 1134,
    1140, 1149, 1162, 1175, 1190, 1200, 1214, 1230, 1237, 1242, 1251, 1259,
    1265, 1273, 1282, 1287, 1292, 1298, 1305, 1311, 1328, 1346, 1351, 1356,
    1363, 1368, 1374, 1381, 1387, 1391, 1397, 1404, 1410, 1417, 1421, 1428,
    1434, 1440, 1446, 1453, 1462, 1469, 1475, 1481, 1485, 1491, 1496, 1504,
    1516, 1530, 1545, 1551, 1556, 1562, 1570, 1581, 1588, 1597, 1604, 1610,
    1616, 1621, 1627, 1634, 1639, 1645, 1651, 1656, 1664, 1669, 1674, 1680,
    1686, 1693, 1704, 1713, 1724, 1731, 1737, 1747, 1752, 1759, 1768, 1781,
    1795, 1808, 1822, 1831, 1847, 1864, 1868, 1874, 0, 7, 13, 20,
    27, 32, 36, 42, 48, 54, 59, 65, 71, 76, 83, 90,
    97, 104, 112, 118, 125, 131, 138, 145, 149, 154, 157, 160,
    167, 172, 177, 183, 188, 194, 198, 204, 210, 213, 219, 225,
    230, 235, 241, 246, 253, 260, 266, 272, 277, 284, 291, 297,
    302, 309, 316, 321, 327, 331, 335, 339, 344, 349, 354, 359,
    364, 371, 378, 382, 387, 394, 399, 403, 408, 416, 421, 426,
    430,
};
static const uint32_t px__ent_cp[2125] = {
    0xc6, 0x26, 0xc1, 0x102, 0xc2, 0x410, 0x1d504, 0xc0,
    0x391, 0x100, 0x2a53, 0x104, 0x1d538, 0x2061, 0xc5, 0x1d49c,
    0x2254, 0xc3, 0xc4, 0x2216, 0x2ae7, 0x2306, 0x411, 0x2235,
    0x212c, 0x392, 0x1d505, 0x1d539, 0x2d8, 0x212c, 0x224e, 0x427,
    0xa9, 0x106, 0x22d2, 0x2145, 0x212d, 0x10c, 0xc7, 0x108,
    0x2230, 0x10a, 0xb8, 0xb7, 0x212d, 0x3a7, 0x2299, 0x2296,
    0x2295, 0x2297, 0x2232, 0x201d, 0x2019, 0x2237, 0x2a74, 0x2261,
    0x222f, 0x222e, 0x2102, 0x2210, 0x2233, 0x2a2f, 0x1d49e, 0x22d3,
    0x224d, 0x2145, 0x2911, 0x402, 0x405, 0x40f, 0x2021, 0x21a1,
    0x2ae4, 0x10e, 0x414, 0x2207, 0x394, 0x1d507, 0xb4, 0x2d9,
    0x2dd, 0x60, 0x2dc, 0x22c4, 0x2146, 0x1d53b, 0xa8, 0x20dc,
    0x2250, 0x222f, 0xa8, 0x21d3, 0x21d0, 0x21d4, 0x2ae4, 0x27f8,
    0x27fa, 0x27f9, 0x21d2, 0x22a8, 0x21d1, 0x21d5, 0x2225, 0x2193,
    0x2913, 0x21f5, 0x311, 0x2950, 0x295e, 0x21bd, 0x2956, 0x295f,
    0x21c1, 0x2957, 0x22a4, 0x21a7, 0x21d3, 0x1d49f, 0x110, 0x14a,
    0xd0, 0xc9, 0x11a, 0xca, 0x42d, 0x116, 0x1d508, 0xc8,
    0x2208, 0x112, 0x25fb, 0x25ab, 0x118, 0x1d53c, 0x395, 0x2a75,
    0x2242, 0x21cc, 0x2130, 0x2a73, 0x397, 0xcb, 0x2203, 0x2147,
    0x424, 0x1d509, 0x25fc, 0x25aa, 0x1d53d, 0x2200, 0x2131, 0x2131,
    0x403, 0x3e, 0x393, 0x3dc, 0x11e, 0x122, 0x11c, 0x413,
    0x120, 0x1d50a, 0x22d9, 0x1d53e, 0x2265, 0x22db, 0x2267, 0x2aa2,
    0x2277, 0x2a7e, 0x2273, 0x1d4a2, 0x226b, 0x42a, 0x2c7, 0x5e,
    0x124, 0x210c, 0x210b, 0x210d, 0x2500, 0x210b, 0x126, 0x224e,
    0x224f, 0x415, 0x132, 0x401, 0xcd, 0xce, 0x418, 0x130,
    0x2111, 0xcc, 0x2111, 0x12a, 0x2148, 0x21d2, 0x222c, 0x222b,
    0x22c2, 0x2063, 0x2062, 0x12e, 0x1d540, 0x399, 0x2110, 0x128,
    0x406, 0xcf, 0x134, 0x419, 0x1d50d, 0x1d541, 0x1d4a5, 0x408,
    0x404, 0x425, 0x40c, 0x39a, 0x136, 0x41a, 0x1d50e, 0x1d542,
    0x1d4a6, 0x409, 0x3c, 0x139, 0x39b, 0x27ea, 0x2112, 0x219e,
    0x13d, 0x13b, 0x41b, 0x27e8, 0x2190, 0x21e4, 0x21c6, 0x2308,
    0x27e6, 0x2961, 0x21c3, 0x2959, 0x230a, 0x2194, 0x294e, 0x22a3,
    0x21a4, 0x295a, 0x22b2, 0x29cf, 0x22b4, 0x2951, 0x2960, 0x21bf,
    0x2958, 0x21bc, 0x2952, 0x21d0, 0x21d4, 0x22da, 0x2266, 0x2276,
    0x2aa1, 0x2a7d, 0x2272, 0x1d50f, 0x22d8, 0x21da, 0x13f, 0x27f5,
    0x27f7, 0x27f6, 0x27f8, 0x27fa, 0x27f9, 0x1d543, 0x2199, 0x2198,
    0x2112, 0x21b0, 0x141, 0x226a, 0x2905, 0x41c, 0x205f, 0x2133,
    0x1d510, 0x2213, 0x1d544, 0x2133, 0x39c, 0x40a, 0x143, 0x147,
    0x145, 0x41d, 0x200b, 0x200b, 0x200b, 0x200b, 0x226b, 0x226a,
    0xa, 0x1d511, 0x2060, 0xa0, 0x2115, 0x2aec, 0x2262, 0x226d,
    0x2226, 0x2209, 0x2260, 0x202242, 0x2204, 0x226f, 0x2271, 0x202267,
    0x20226b, 0x2279, 0x202a7e, 0x2275, 0x20224e, 0x20224f, 0x22ea, 0x2029cf,
    0x22ec, 0x226e, 0x2270, 0x2278, 0x20226a, 0x202a7d, 0x2274, 0x202aa2,
    0x202aa1, 0x2280, 0x202aaf, 0x22e0, 0x220c, 0x22eb, 0x2029d0, 0x22ed,
    0x20228f, 0x22e2, 0x202290, 0x22e3, 0x402282, 0x2288, 0x2281, 0x202ab0,
    0x22e1, 0x20227f, 0x402283, 0x2289, 0x2241, 0x2244, 0x2247, 0x2249,
    0x2224, 0x1d4a9, 0xd1, 0x39d, 0x152, 0xd3, 0xd4, 0x41e,
    0x150, 0x1d512, 0xd2, 0x14c, 0x3a9, 0x39f, 0x1d546, 0x201c,
    0x2018, 0x2a54, 0x1d4aa, 0xd8, 0xd5, 0x2a37, 0xd6, 0x203e,
    0x23de, 0x23b4, 0x23dc, 0x2202, 0x41f, 0x1d513, 0x3a6, 0x3a0,
    0xb1, 0x210c, 0x2119, 0x2abb, 0x227a, 0x2aaf, 0x227c, 0x227e,
    0x2033, 0x220f, 0x2237, 0x221d, 0x1d4ab, 0x3a8, 0x22, 0x1d514,
    0x211a, 0x1d4ac, 0x2910, 0xae, 0x154, 0x27eb, 0x21a0, 0x2916,
    0x158, 0x156, 0x420, 0x211c, 0x220b, 0x21cb, 0x296f, 0x211c,
    0x3a1, 0x27e9, 0x2192, 0x21e5, 0x21c4, 0x2309, 0x27e7, 0x295d,
    0x21c2, 0x2955, 0x230b, 0x22a2, 0x21a6, 0x295b, 0x22b3, 0x29d0,
    0x22b5, 0x294f, 0x295c, 0x21be, 0x2954, 0x21c0, 0x2953, 0x21d2,
    0x211d, 0x2970, 0x21db, 0x211b, 0x21b1, 0x29f4, 0x429, 0x428,
    0x42c, 0x15a, 0x2abc, 0x160, 0x15e, 0x15c, 0x421, 0x1d516,
    0x2193, 0x2190, 0x2192, 0x2191, 0x3a3, 0x2218, 0x1d54a, 0x221a,
    0x25a1, 0x2293, 0x228f, 0x2291, 0x2290, 0x2292, 0x2294, 0x1d4ae,
    0x22c6, 0x22d0, 0x22d0, 0x2286, 0x227b, 0x2ab0, 0x227d, 0x227f,
    0x220b, 0x2211, 0x22d1, 0x2283, 0x2287, 0x22d1, 0xde, 0x2122,
    0x40b, 0x426, 0x9, 0x3a4, 0x164, 0x162, 0x422, 0x1d517,
    0x2234, 0x398, 0x60205f, 0x2009, 0x223c, 0x2243, 0x2245, 0x2248,
    0x1d54b, 0x20db, 0x1d4af, 0x166, 0xda, 0x219f, 0x2949, 0x40e,
    0x16c, 0xdb, 0x423, 0x170, 0x1d518, 0xd9, 0x16a, 0x5f,
    0x23df, 0x23b5, 0x23dd, 0x22c3, 0x228e, 0x172, 0x1d54c, 0x2191,
    0x2912, 0x21c5, 0x2195, 0x296e, 0x22a5, 0x21a5, 0x21d1, 0x21d5,
    0x2196, 0x2197, 0x3d2, 0x3a5, 0x16e, 0x1d4b0, 0x168, 0xdc,
    0x22ab, 0x2aeb, 0x412, 0x22a9, 0x2ae6, 0x22c1, 0x2016, 0x2016,
    0x2223, 0x7c, 0x2758, 0x2240, 0x200a, 0x1d519, 0x1d54d, 0x1d4b1,
    0x22aa, 0x174, 0x22c0, 0x1d51a, 0x1d54e, 0x1d4b2, 0x1d51b, 0x39e,
    0x1d54f, 0x1d4b3, 0x42f, 0x407, 0x42e, 0xdd, 0x176, 0x42b,
    0x1d51c, 0x1d550, 0x1d4b4, 0x178, 0x416, 0x179, 0x17d, 0x417,
    0x17b, 0x200b, 0x396, 0x2128, 0x2124, 0x1d4b5, 0xe1, 0x103,
    0x223e, 0x80223e, 0x223f, 0xe2, 0xb4, 0x430, 0xe6, 0x2061,
    0x1d51e, 0xe0, 0x2135, 0x2135, 0x3b1, 0x101, 0x2a3f, 0x26,
    0x2227, 0x2a55, 0x2a5c, 0x2a58, 0x2a5a, 0x2220, 0x29a4, 0x2220,
    0x2221, 0x29a8, 0x29a9, 0x29aa, 0x29ab, 0x29ac, 0x29ad, 0x29ae,
    0x29af, 0x221f, 0x22be, 0x299d, 0x2222, 0xc5, 0x237c, 0x105,
    0x1d552, 0x2248, 0x2a70, 0x2a6f, 0x224a, 0x224b, 0x27, 0x2248,
    0x224a, 0xe5, 0x1d4b6, 0x2a, 0x2248, 0x224d, 0xe3, 0xe4,
    0x2233, 0x2a11, 0x2aed, 0x224c, 0x3f6, 0x2035, 0x223d, 0x22cd,
    0x22bd, 0x2305, 0x2305, 0x23b5, 0x23b6, 0x224c, 0x431, 0x201e,
    0x2235, 0x2235, 0x29b0, 0x3f6, 0x212c, 0x3b2, 0x2136, 0x226c,
    0x1d51f, 0x22c2, 0x25ef, 0x22c3, 0x2a00, 0x2a01, 0x2a02, 0x2a06,
    0x2605, 0x25bd, 0x25b3, 0x2a04, 0x22c1, 0x22c0, 0x290d, 0x29eb,
    0x25aa, 0x25b4, 0x25be, 0x25c2, 0x25b8, 0x2423, 0x2592, 0x2591,
    0x2593, 0x2588, 0xa0003d, 0xa02261, 0x2310, 0x1d553, 0x22a5, 0x22a5,
    0x22c8, 0x2557, 0x2554, 0x2556, 0x2553, 0x2550, 0x2566, 0x2569,
    0x2564, 0x2567, 0x255d, 0x255a, 0x255c, 0x2559, 0x2551, 0x256c,
    0x2563, 0x2560, 0x256b, 0x2562, 0x255f, 0x29c9, 0x2555, 0x2552,
    0x2510, 0x250c, 0x2500, 0x2565, 0x2568, 0x252c, 0x2534, 0x229f,
    0x229e, 0x22a0, 0x255b, 0x2558, 0x2518, 0x2514, 0x2502, 0x256a,
    0x2561, 0x255e, 0x253c, 0x2524, 0x251c, 0x2035, 0x2d8, 0xa6,
    0x1d4b7, 0x204f, 0x223d, 0x22cd, 0x5c, 0x29c5, 0x27c8, 0x2022,
    0x2022, 0x224e, 0x2aae, 0x224f, 0x224f, 0x107, 0x2229, 0x2a44,
    0x2a49, 0x2a4b, 0x2a47, 0x2a40, 0xc02229, 0x2041, 0x2c7, 0x2a4d,
    0x10d, 0xe7, 0x109, 0x2a4c, 0x2a50, 0x10b, 0xb8, 0x29b2,
    0xa2, 0xb7, 0x1d520, 0x447, 0x2713, 0x2713, 0x3c7, 0x25cb,
    0x29c3, 0x2c6, 0x2257, 0x21ba, 0x21bb, 0xae, 0x24c8, 0x229b,
    0x229a, 0x229d, 0x2257, 0x2a10, 0x2aef, 0x29c2, 0x2663, 0x2663,
    0x3a, 0x2254, 0x2254, 0x2c, 0x40, 0x2201, 0x2218, 0x2201,
    0x2102, 0x2245, 0x2a6d, 0x222e, 0x1d554, 0x2210, 0xa9, 0x2117,
    0x21b5, 0x2717, 0x1d4b8, 0x2acf, 0x2ad1, 0x2ad0, 0x2ad2, 0x22ef,
    0x2938, 0x2935, 0x22de, 0x22df, 0x21b6, 0x293d, 0x222a, 0x2a48,
    0x2a46, 0x2a4a, 0x228d, 0x2a45, 0xc0222a, 0x21b7, 0x293c, 0x22de,
    0x22df, 0x22ce, 0x22cf, 0xa4, 0x21b6, 0x21b7, 0x22ce, 0x22cf,
    0x2232, 0x2231, 0x232d, 0x21d3, 0x2965, 0x2020, 0x2138, 0x2193,
    0x2010, 0x22a3, 0x290f, 0x2dd, 0x10f, 0x434, 0x2146, 0x2021,
    0x21ca, 0x2a77, 0xb0, 0x3b4, 0x29b1, 0x297f, 0x1d521, 0x21c3,
    0x21c2, 0x22c4, 0x22c4, 0x2666, 0x2666, 0xa8, 0x3dd, 0x22f2,
    0xf7, 0xf7, 0x22c7, 0x22c7, 0x452, 0x231e, 0x230d, 0x24,
    0x1d555, 0x2d9, 0x2250, 0x2251, 0x2238, 0x2214, 0x22a1, 0x2306,
    0x2193, 0x21ca, 0x21c3, 0x21c2, 0x2910, 0x231f, 0x230c, 0x1d4b9,
    0x455, 0x29f6, 0x111, 0x22f1, 0x25bf, 0x25be, 0x21f5, 0x296f,
    0x29a6, 0x45f, 0x27ff, 0x2a77, 0x2251, 0xe9, 0x2a6e, 0x11b,
    0x2256, 0xea, 0x2255, 0x44d, 0x117, 0x2147, 0x2252, 0x1d522,
    0x2a9a, 0xe8, 0x2a96, 0x2a98, 0x2a99, 0x23e7, 0x2113, 0x2a95,
    0x2a97, 0x113, 0x2205, 0x2205, 0x2205, 0x2003, 0x2004, 0x2005,
    0x14b, 0x2002, 0x119, 0x1d556, 0x22d5, 0x29e3, 0x2a71, 0x3b5,
    0x3b5, 0x3f5, 0x2256, 0x2255, 0x2242, 0x2a96, 0x2a95, 0x3d,
    0x225f, 0x2261, 0x2a78, 0x29e5, 0x2253, 0x2971, 0x212f, 0x2250,
    0x2242, 0x3b7, 0xf0, 0xeb, 0x20ac, 0x21, 0x2203, 0x2130,
    0x2147, 0x2252, 0x444, 0x2640, 0xfb03, 0xfb00, 0xfb04, 0x1d523,
    0xfb01, 0xe00066, 0x266d, 0xfb02, 0x25b1, 0x192, 0x1d557, 0x2200,
    0x22d4, 0x2ad9, 0x2a0d, 0xbd, 0x2153, 0xbc, 0x2155, 0x2159,
    0x215b, 0x2154, 0x2156, 0xbe, 0x2157, 0x215c, 0x2158, 0x215a,
    0x215d, 0x215e, 0x2044, 0x2322, 0x1d4bb, 0x2267, 0x2a8c, 0x1f5,
    0x3b3, 0x3dd, 0x2a86, 0x11f, 0x11d, 0x433, 0x121, 0x2265,
    0x22db, 0x2265, 0x2267, 0x2a7e, 0x2a7e, 0x2aa9, 0x2a80, 0x2a82,
    0x2a84, 0xc022db, 0x2a94, 0x1d524, 0x226b, 0x22d9, 0x2137, 0x453,
    0x2277, 0x2a92, 0x2aa5, 0x2aa4, 0x2269, 0x2a8a, 0x2a8a, 0x2a88,
    0x2a88, 0x2269, 0x22e7, 0x1d558, 0x60, 0x210a, 0x2273, 0x2a8e,
    0x2a90, 0x3e, 0x2aa7, 0x2a7a, 0x22d7, 0x2995, 0x2a7c, 0x2a86,
    0x2978, 0x22d7, 0x22db, 0x2a8c, 0x2277, 0x2273, 0xc02269, 0xc02269,
    0x21d4, 0x200a, 0xbd, 0x210b, 0x44a, 0x2194, 0x2948, 0x21ad,
    0x210f, 0x125, 0x2665, 0x2665, 0x2026, 0x22b9, 0x1d525, 0x2925,
    0x2926, 0x21ff, 0x223b, 0x21a9, 0x21aa, 0x1d559, 0x2015, 0x1d4bd,
    0x210f, 0x127, 0x2043, 0x2010, 0xed, 0x2063, 0xee, 0x438,
    0x435, 0xa1, 0x21d4, 0x1d526, 0xec, 0x2148, 0x2a0c, 0x222d,
    0x29dc, 0x2129, 0x133, 0x12b, 0x2111, 0x2110, 0x2111, 0x131,
    0x22b7, 0x1b5, 0x2208, 0x2105, 0x221e, 0x29dd, 0x131, 0x222b,
    0x22ba, 0x2124, 0x22ba, 0x2a17, 0x2a3c, 0x451, 0x12f, 0x1d55a,
    0x3b9, 0x2a3c, 0xbf, 0x1d4be, 0x2208, 0x22f9, 0x22f5, 0x22f4,
    0x22f3, 0x2208, 0x2062, 0x129, 0x456, 0xef, 0x135, 0x439,
    0x1d527, 0x237, 0x1d55b, 0x1d4bf, 0x458, 0x454, 0x3ba, 0x3f0,
    0x137, 0x43a, 0x1d528, 0x138, 0x445, 0x45c, 0x1d55c, 0x1d4c0,
    0x21da, 0x21d0, 0x291b, 0x290e, 0x2266, 0x2a8b, 0x2962, 0x13a,
    0x29b4, 0x2112, 0x3bb, 0x27e8, 0x2991, 0x27e8, 0x2a85, 0xab,
    0x2190, 0x21e4, 0x291f, 0x291d, 0x21a9, 0x21ab, 0x2939, 0x2973,
    0x21a2, 0x2aab, 0x2919, 0x2aad, 0xc02aad, 0x290c, 0x2772, 0x7b,
    0x5b, 0x298b, 0x298f, 0x298d, 0x13e, 0x13c, 0x2308, 0x7b,
    0x43b, 0x2936, 0x201c, 0x201e, 0x2967, 0x294b, 0x21b2, 0x2264,
    0x2190, 0x21a2, 0x21bd, 0x21bc, 0x21c7, 0x2194, 0x21c6, 0x21cb,
    0x21ad, 0x22cb, 0x22da, 0x2264, 0x2266, 0x2a7d, 0x2a7d, 0x2aa8,
    0x2a7f, 0x2a81, 0x2a83, 0xc022da, 0x2a93, 0x2a85, 0x22d6, 0x22da,
    0x2a8b, 0x2276, 0x2272, 0x297c, 0x230a, 0x1d529, 0x2276, 0x2a91,
    0x21bd, 0x21bc, 0x296a, 0x2584, 0x459, 0x226a, 0x21c7, 0x231e,
    0x296b, 0x25fa, 0x140, 0x23b0, 0x23b0, 0x2268, 0x2a89, 0x2a89,
    0x2a87, 0x2a87, 0x2268, 0x22e6, 0x27ec, 0x21fd, 0x27e6, 0x27f5,
    0x27f7, 0x27fc, 0x27f6, 0x21ab, 0x21ac, 0x2985, 0x1d55d, 0x2a2d,
    0x2a34, 0x2217, 0x5f, 0x25ca, 0x25ca, 0x29eb, 0x28, 0x2993,
    0x21c6, 0x231f, 0x21cb, 0x296d, 0x200e, 0x22bf, 0x2039, 0x1d4c1,
    0x21b0, 0x2272, 0x2a8d, 0x2a8f, 0x5b, 0x2018, 0x201a, 0x142,
    0x3c, 0x2aa6, 0x2a79, 0x22d6, 0x22cb, 0x22c9, 0x2976, 0x2a7b,
    0x2996, 0x25c3, 0x22b4, 0x25c2, 0x294a, 0x2966, 0xc02268, 0xc02268,
    0x223a, 0xaf, 0x2642, 0x2720, 0x2720, 0x21a6, 0x21a6, 0x21a7,
    0x21a4, 0x21a5, 0x25ae, 0x2a29, 0x43c, 0x2014, 0x2221, 0x1d52a,
    0x2127, 0xb5, 0x2223, 0x2a, 0x2af0, 0xb7, 0x2212, 0x229f,
    0x2238, 0x2a2a, 0x2adb, 0x2026, 0x2213, 0x22a7, 0x1d55e, 0x2213,
    0x1d4c2, 0x223e, 0x3bc, 0x22b8, 0x22b8, 0x2022d9, 0x40226b, 0x20226b,
    0x21cd, 0x21ce, 0x2022d8, 0x40226a, 0x20226a, 0x21cf, 0x22af, 0x22ae,
    0x2207, 0x144, 0x402220, 0x2249, 0x202a70, 0x20224b, 0x149, 0x2249,
    0x266e, 0x266e, 0x2115, 0xa0, 0x20224e, 0x20224f, 0x2a43, 0x148,
    0x146, 0x2247, 0x202a6d, 0x2a42, 0x43d, 0x2013, 0x2260, 0x21d7,
    0x2924, 0x2197, 0x2197, 0x202250, 0x2262, 0x2928, 0x202242, 0x2204,
    0x2204, 0x1d52b, 0x202267, 0x2271, 0x2271, 0x202267, 0x202a7e, 0x202a7e,
    0x2275, 0x226f, 0x226f, 0x21ce, 0x21ae, 0x2af2, 0x220b, 0x22fc,
    0x22fa, 0x220b, 0x45a, 0x21cd, 0x202266, 0x219a, 0x2025, 0x2270,
    0x219a, 0x21ae, 0x2270, 0x202266, 0x202a7d, 0x202a7d, 0x226e, 0x2274,
    0x226e, 0x22ea, 0x22ec, 0x2224, 0x1d55f, 0xac, 0x2209, 0x2022f9,
    0x2022f5, 0x2209, 0x22f7, 0x22f6, 0x220c, 0x220c, 0x22fe, 0x22fd,
    0x2226, 0x2226, 0xa02afd, 0x202202, 0x2a14, 0x2280, 0x22e0, 0x202aaf,
    0x2280, 0x202aaf, 0x21cf, 0x219b, 0x202933, 0x20219d, 0x219b, 0x22eb,
    0x22ed, 0x2281, 0x22e1, 0x202ab0, 0x1d4c3, 0x2224, 0x2226, 0x2241,
    0x2244, 0x2244, 0x2224, 0x2226, 0x22e2, 0x22e3, 0x2284, 0x202ac5,
    0x2288, 0x402282, 0x2288, 0x202ac5, 0x2281, 0x202ab0, 0x2285, 0x202ac6,
    0x2289, 0x402283, 0x2289, 0x202ac6, 0x2279, 0xf1, 0x2278, 0x22ea,
    0x22ec, 0x22eb, 0x22ed, 0x3bd, 0x23, 0x2116, 0x2007, 0x22ad,
    0x2904, 0x40224d, 0x22ac, 0x402265, 0x40003e, 0x29de, 0x2902, 0x402264,
    0x40003c, 0x4022b4, 0x2903, 0x4022b5, 0x40223c, 0x21d6, 0x2923, 0x2196,
    0x2196, 0x2927, 0x24c8, 0xf3, 0x229b, 0x229a, 0xf4, 0x43e,
    0x229d, 0x151, 0x2a38, 0x2299, 0x29bc, 0x153, 0x29bf, 0x1d52c,
    0x2db, 0xf2, 0x29c1, 0x29b5, 0x3a9, 0x222e, 0x21ba, 0x29be,
    0x29bb, 0x203e, 0x29c0, 0x14d, 0x3c9, 0x3bf, 0x29b6, 0x2296,
    0x1d560, 0x29b7, 0x29b9, 0x2295, 0x2228, 0x21bb, 0x2a5d, 0x2134,
    0x2134, 0xaa, 0xba, 0x22b6, 0x2a56, 0x2a57, 0x2a5b, 0x2134,
    0xf8, 0x2298, 0xf5, 0x2297, 0x2a36, 0xf6, 0x233d, 0x2225,
    0xb6, 0x2225, 0x2af3, 0x2afd, 0x2202, 0x43f, 0x25, 0x2e,
    0x2030, 0x22a5, 0x2031, 0x1d52d, 0x3c6, 0x3d5, 0x2133, 0x260e,
    0x3c0, 0x22d4, 0x3d6, 0x210f, 0x210e, 0x210f, 0x2b, 0x2a23,
    0x229e, 0x2a22, 0x2214, 0x2a25, 0x2a72, 0xb1, 0x2a26, 0x2a27,
    0xb1, 0x2a15, 0x1d561, 0xa3, 0x227a, 0x2ab3, 0x2ab7, 0x227c,
    0x2aaf, 0x227a, 0x2ab7, 0x227c, 0x2aaf, 0x2ab9, 0x2ab5, 0x22e8,
    0x227e, 0x2032, 0x2119, 0x2ab5, 0x2ab9, 0x22e8, 0x220f, 0x232e,
    0x2312, 0x2313, 0x221d, 0x221d, 0x227e, 0x22b0, 0x1d4c5, 0x3c8,
    0x2008, 0x1d52e, 0x2a0c, 0x1d562, 0x2057, 0x1d4c6, 0x210d, 0x2a16,
    0x3f, 0x225f, 0x22, 0x21db, 0x21d2, 0x291c, 0x290f, 0x2964,
    0x100223d, 0x155, 0x221a, 0x29b3, 0x27e9, 0x2992, 0x29a5, 0x27e9,
    0xbb, 0x2192, 0x2975, 0x21e5, 0x2920, 0x2933, 0x291e, 0x21aa,
    0x21ac, 0x2945, 0x2974, 0x21a3, 0x219d, 0x291a, 0x2236, 0x211a,
    0x290d, 0x2773, 0x7d, 0x5d, 0x298c, 0x298e, 0x2990, 0x159,
    0x157, 0x2309, 0x7d, 0x440, 0x2937, 0x2969, 0x201d, 0x201d,
    0x21b3, 0x211c, 0x211b, 0x211c, 0x211d, 0x25ad, 0xae, 0x297d,
    0x230b, 0x1d52f, 0x21c1, 0x21c0, 0x296c, 0x3c1, 0x3f1, 0x2192,
    0x21a3, 0x21c1, 0x21c0, 0x21c4, 0x21cc, 0x21c9, 0x219d, 0x22cc,
    0x2da, 0x2253, 0x21c4, 0x21cc, 0x200f, 0x23b1, 0x23b1, 0x2aee,
    0x27ed, 0x21fe, 0x27e7, 0x2986, 0x1d563, 0x2a2e, 0x2a35, 0x29,
    0x2994, 0x2a12, 0x21c9, 0x203a, 0x1d4c7, 0x21b1, 0x5d, 0x2019,
    0x2019, 0x22cc, 0x22ca, 0x25b9, 0x22b5, 0x25b8, 0x29ce, 0x2968,
    0x211e, 0x15b, 0x201a, 0x227b, 0x2ab4, 0x2ab8, 0x161, 0x227d,
    0x2ab0, 0x15f, 0x15d, 0x2ab6, 0x2aba, 0x22e9, 0x2a13, 0x227f,
    0x441, 0x22c5, 0x22a1, 0x2a66, 0x21d8, 0x2925, 0x2198, 0x2198,
    0xa7, 0x3b, 0x2929, 0x2216, 0x2216, 0x2736, 0x1d530, 0x2322,
    0x266f, 0x449, 0x448, 0x2223, 0x2225, 0xad, 0x3c3, 0x3c2,
    0x3c2, 0x223c, 0x2a6a, 0x2243, 0x2243, 0x2a9e, 0x2aa0, 0x2a9d,
    0x2a9f, 0x2246, 0x2a24, 0x2972, 0x2190, 0x2216, 0x2a33, 0x29e4,
    0x2223, 0x2323, 0x2aaa, 0x2aac, 0xc02aac, 0x44c, 0x2f, 0x29c4,
    0x233f, 0x1d564, 0x2660, 0x2660, 0x2225, 0x2293, 0xc02293, 0x2294,
    0xc02294, 0x228f, 0x2291, 0x228f, 0x2291, 0x2290, 0x2292, 0x2290,
    0x2292, 0x25a1, 0x25a1, 0x25aa, 0x25aa, 0x2192, 0x1d4c8, 0x2216,
    0x2323, 0x22c6, 0x2606, 0x2605, 0x3f5, 0x3d5, 0xaf, 0x2282,
    0x2ac5, 0x2abd, 0x2286, 0x2ac3, 0x2ac1, 0x2acb, 0x228a, 0x2abf,
    0x2979, 0x2282, 0x2286, 0x2ac5, 0x228a, 0x2acb, 0x2ac7, 0x2ad5,
    0x2ad3, 0x227b, 0x2ab8, 0x227d, 0x2ab0, 0x2aba, 0x2ab6, 0x22e9,
    0x227f, 0x2211, 0x266a, 0x2283, 0xb9, 0xb2, 0xb3, 0x2ac6,
    0x2abe, 0x2ad8, 0x2287, 0x2ac4, 0x27c9, 0x2ad7, 0x297b, 0x2ac2,
    0x2acc, 0x228b, 0x2ac0, 0x2283, 0x2287, 0x2ac6, 0x228b, 0x2acc,
    0x2ac8, 0x2ad4, 0x2ad6, 0x21d9, 0x2926, 0x2199, 0x2199, 0x292a,
    0xdf, 0x2316, 0x3c4, 0x23b4, 0x165, 0x163, 0x442, 0x20db,
    0x2315, 0x1d531, 0x2234, 0x2234, 0x3b8, 0x3d1, 0x3d1, 0x2248,
    0x223c, 0x2009, 0x2248, 0x223c, 0xfe, 0x2dc, 0xd7, 0x22a0,
    0x2a31, 0x2a30, 0x222d, 0x2928, 0x22a4, 0x2336, 0x2af1, 0x1d565,
    0x2ada, 0x2929, 0x2034, 0x2122, 0x25b5, 0x25bf, 0x25c3, 0x22b4,
    0x225c, 0x25b9, 0x22b5, 0x25ec, 0x225c, 0x2a3a, 0x2a39, 0x29cd,
    0x2a3b, 0x23e2, 0x1d4c9, 0x446, 0x45b, 0x167, 0x226c, 0x219e,
    0x21a0, 0x21d1, 0x2963, 0xfa, 0x2191, 0x45e, 0x16d, 0xfb,
    0x443, 0x21c5, 0x171, 0x296e, 0x297e, 0x1d532, 0xf9, 0x21bf,
    0x21be, 0x2580, 0x231c, 0x231c, 0x230f, 0x25f8, 0x16b, 0xa8,
    0x173, 0x1d566, 0x2191, 0x2195, 0x21bf, 0x21be, 0x228e, 0x3c5,
    0x3d2, 0x3c5, 0x21c8, 0x231d, 0x231d, 0x230e, 0x16f, 0x25f9,
    0x1d4ca, 0x22f0, 0x169, 0x25b5, 0x25b4, 0x21c8, 0xfc, 0x29a7,
    0x21d5, 0x2ae8, 0x2ae9, 0x22a8, 0x299c, 0x3f5, 0x3f0, 0x2205,
    0x3d5, 0x3d6, 0x221d, 0x2195, 0x3f1, 0x3c2, 0xc0228a, 0xc02acb,
    0xc0228b, 0xc02acc, 0x3d1, 0x22b2, 0x22b3, 0x432, 0x22a2, 0x2228,
    0x22bb, 0x225a, 0x22ee, 0x7c, 0x7c, 0x1d533, 0x22b2, 0x402282,
    0x402283, 0x1d567, 0x221d, 0x22b3, 0x1d4cb, 0xc02acb, 0xc0228a, 0xc02acc,
    0xc0228b, 0x299a, 0x175, 0x2a5f, 0x2227, 0x2259, 0x2118, 0x1d534,
    0x1d568, 0x2118, 0x2240, 0x2240, 0x1d4cc, 0x22c2, 0x25ef, 0x22c3,
    0x25bd, 0x1d535, 0x27fa, 0x27f7, 0x3be, 0x27f8, 0x27f5, 0x27fc,
    0x22fb, 0x2a00, 0x1d569, 0x2a01, 0x2a02, 0x27f9, 0x27f6, 0x1d4cd,
    0x2a06, 0x2a04, 0x25b3, 0x22c1, 0x22c0, 0xfd, 0x44f, 0x177,
    0x44b, 0xa5, 0x1d536, 0x457, 0x1d56a, 0x1d4ce, 0x44e, 0xff,
    0x17a, 0x17e, 0x437, 0x17c, 0x2128, 0x3b6, 0x1d537, 0x436,
    0x21dd, 0x1d56b, 0x1d4cf, 0x200d, 0x200c,
};
static const uint32_t px__ent_cp2[8] = {
    0x338, 0x20d2, 0x200a, 0x333, 0x20e5, 0xfe00, 0x6a, 0x331,
};
/* --- generated by tools/gen_tables.py: end --- */
#endif

static size_t px__utf8(uint32_t cp, char *out) {
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    if (cp < 0x800) { out[0] = (char)(0xC0 | (cp >> 6)); out[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12)); out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18)); out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

PX_DEF size_t px_entity(const char *name, size_t len, int html, char *out) {
    if (len >= 2 && name[0] == '#') {
        uint32_t cp = 0;
        size_t i = 1;
        int hex = name[1] == 'x' || name[1] == 'X';
        if (hex) i++;
        if (i >= len) return 0;
        for (; i < len; i++) {
            char c = name[i];
            uint32_t d;
            if (c >= '0' && c <= '9') d = (uint32_t)(c - '0');
            else if (hex && (c | 0x20) >= 'a' && (c | 0x20) <= 'f') d = (uint32_t)((c | 0x20) - 'a' + 10);
            else return 0;
            cp = cp * (hex ? 16 : 10) + d;
            if (cp > 0x10FFFF) cp = 0x110000;   /* (stays too big) */
        }
        /* (none, a surrogate, too big: the replacement character - in HTML;
         * in XML, not a character at all) */
        if (cp == 0 || (cp >= 0xD800 && cp <= 0xDFFF) || cp > 0x10FFFF) {
            if (!html) return 0;
            cp = 0xFFFD;
        }
        return px__utf8(cp, out);
    }
    switch (len) {
        case 2:
            if (name[0] == 'l' && name[1] == 't') { out[0] = '<'; return 1; }
            if (name[0] == 'g' && name[1] == 't') { out[0] = '>'; return 1; }
            break;
        case 3:
            if (memcmp(name, "amp", 3) == 0) { out[0] = '&'; return 1; }
            break;
        case 4:
            if (memcmp(name, "quot", 4) == 0) { out[0] = '"'; return 1; }
            if (memcmp(name, "apos", 4) == 0) { out[0] = '\''; return 1; }
            break;
    }
#ifndef PX_NO_HTML_ENTITIES
    if (html && len < 40) {
        size_t lo = 0, hi = PX__ENTITIES;
        while (lo < hi) {
            size_t mid = (lo + hi) / 2;
            const char *e = px__ent_names[mid / PX__ENTITY_CHUNK] + px__ent_off[mid];
            int c = strncmp(e, name, len);
            if (c == 0) c = e[len] ? 1 : 0;
            if (c == 0) {
                uint32_t v = px__ent_cp[mid];
                size_t n = px__utf8(v & 0x1FFFFF, out);
                if (v >> 21) n += px__utf8(px__ent_cp2[(v >> 21) - 1], out + n);
                return n;
            }
            if (c < 0) lo = mid + 1;
            else hi = mid;
        }
    }
#endif
    return 0;
}

/*----------------------------------------------------------------------------
 * Reading
 *--------------------------------------------------------------------------*/

struct px_doc {
    px_node *nodes;
    size_t   count;
    char    *owned;
    void    *spilled;   /* (texts that grew decoded: a list of blocks) */
};

typedef struct px__open {
    uint32_t    index;      /* the element's node                            */
    uint32_t    lastChild;  /* (UINT32_MAX: none yet)                        */
    uint32_t    children;
    int         what;       /* (HTML: which tag)                             */
} px__open;

typedef struct px__parser {
    char       *text, *p, *end;
    const char *original;   /* (for where an error is: the text as it was)   */
    unsigned    flags;
    int         html, lenient;
    px_node    *nodes;
    size_t      count, cap;
    px__open   *stack;
    size_t      depth, scap;
    int         hadRoot;
    int         noPiEnd;    /* (there's no ?> further on: looked for already)  */
    px_error   *err;
    int         failed;
    void       *spilled;
} px__parser;

#define PX__NONE 0xFFFFFFFFu

static void px__where(const char *text, size_t offset, const char *msg, px_error *e) {
    size_t line = 1, col = 1;
    for (size_t i = 0; i < offset; i++) {
        if (text[i] == '\n') { line++; col = 1; }
        else if (((uint8_t)text[i] & 0xC0) != 0x80) col++;
    }
    e->msg = msg;
    e->offset = offset;
    e->line = line;
    e->column = col;
}

static int px__fail(px__parser *P, const char *at, const char *msg) {
    if (!P->failed) {
        P->failed = 1;
        if (P->err) px__where(P->original ? P->original : P->text, (size_t)(at - P->text), msg, P->err);
    }
    return 0;
}

/* a new node (its index): a child of the innermost open element */
static uint32_t px__add(px__parser *P, int type, int child) {
    if (P->count == P->cap) {
        size_t cap = P->cap * 2;
        px_node *n = (px_node *)PX_REALLOC(P->nodes, cap * sizeof(px_node));
        if (!n) { px__fail(P, P->p, "out of memory"); return PX__NONE; }
        P->nodes = n;
        P->cap = cap;
    }
    uint32_t i = (uint32_t)P->count++;
    px_node *n = &P->nodes[i];
    memset(n, 0, sizeof *n);
    n->type = (uint8_t)type;
    n->span = 1;
    if (child) {
        px__open *o = &P->stack[P->depth - 1];
        o->lastChild = i;
        o->children++;
    }
    return i;
}

/* the innermost open element: closed */
static void px__close(px__parser *P) {
    px__open *o = &P->stack[--P->depth];
    px_node *n = &P->nodes[o->index];
    n->span = (uint32_t)(P->count - o->index);
    n->vlen = o->children;
    if (o->lastChild != PX__NONE) P->nodes[o->lastChild].last = 1;
}

static int px__open_element(px__parser *P, uint32_t index) {
    if (P->depth == P->scap) {
        size_t cap = P->scap * 2;
        px__open *s = (px__open *)PX_REALLOC(P->stack, cap * sizeof(px__open));
        if (!s) return px__fail(P, P->p, "out of memory");
        P->stack = s;
        P->scap = cap;
    }
    if (P->depth > PX_MAX_DEPTH) return px__fail(P, P->p, "nested too deep");
    P->stack[P->depth].index = index;
    P->stack[P->depth].lastChild = PX__NONE;
    P->stack[P->depth].children = 0;
    P->stack[P->depth].what = 0;
    P->depth++;
    return 1;
}

/* (character classes: 1 whitespace, 2 a name may start with it, 4 a name may
 * go on with it - XML's are more than these, but anything past ASCII is fine) */
static const uint8_t px__class[256] = {
    0,0,0,0,0,0,0,0, 0,1,1,0,0,1,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,
    1,0,0,0,0,0,0,0, 0,0,0,0,0,4,4,0, 4,4,4,4,4,4,4,4, 4,4,6,0,0,0,0,0,
    0,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,0,0,0,0,6,
    0,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,0,0,0,0,0,
    6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,
    6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,
    6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6,
    6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6, 6,6,6,6,6,6,6,6
};
#define PX__SPACE(c) (px__class[(uint8_t)(c)] & 1)
#define PX__START(c) (px__class[(uint8_t)(c)] & 2)
#define PX__NAME(c)  (px__class[(uint8_t)(c)] & 4)

/* (8 bytes at a time: as SWAR) */
#define PX__ONES  0x0101010101010101ULL
#define PX__HIGHS 0x8080808080808080ULL
PX__INLINE uint64_t px__has(uint64_t v, uint8_t c) {
    uint64_t x = v ^ (PX__ONES * c);
    return (x - PX__ONES) & ~x & PX__HIGHS;
}

static void px__lower(char *s, size_t n) {
    for (size_t i = 0; i < n; i++) if (s[i] >= 'A' && s[i] <= 'Z') s[i] = (char)(s[i] + 32);
}



/* HTML tags: which one (for the ends HTML implies) & what it does */
enum {
    PX__T_P = 1, PX__T_LI, PX__T_DT, PX__T_DD, PX__T_TD, PX__T_TH, PX__T_TR,
    PX__T_THEAD, PX__T_TBODY, PX__T_TFOOT, PX__T_OPTION, PX__T_OPTGROUP,
    PX__F_CLOSES_P = 1 << 8,    /* a <p> open: ended by it                  */
    PX__F_VOID     = 1 << 9,    /* no content, no end tag                   */
    PX__F_RAW      = 1 << 10,   /* raw text, up to its end tag              */
    PX__F_RCDATA   = 1 << 11    /* text (entities resolved), up to its end  */
};

typedef struct px__tagdef { const char *name; int what; } px__tagdef;

/* (by length - one list each) */
static const px__tagdef px__tags1[] = { {"p", PX__T_P | PX__F_CLOSES_P}, {NULL, 0} };
static const px__tagdef px__tags2[] = {
    {"li", PX__T_LI | PX__F_CLOSES_P}, {"dt", PX__T_DT | PX__F_CLOSES_P}, {"dd", PX__T_DD | PX__F_CLOSES_P},
    {"td", PX__T_TD}, {"th", PX__T_TH}, {"tr", PX__T_TR}, {"br", PX__F_VOID}, {"hr", PX__F_VOID | PX__F_CLOSES_P},
    {"h1", PX__F_CLOSES_P}, {"h2", PX__F_CLOSES_P}, {"h3", PX__F_CLOSES_P}, {"h4", PX__F_CLOSES_P},
    {"h5", PX__F_CLOSES_P}, {"h6", PX__F_CLOSES_P}, {"ul", PX__F_CLOSES_P}, {"ol", PX__F_CLOSES_P},
    {"dl", PX__F_CLOSES_P}, {NULL, 0}
};
static const px__tagdef px__tags3[] = {
    {"div", PX__F_CLOSES_P}, {"img", PX__F_VOID}, {"col", PX__F_VOID}, {"wbr", PX__F_VOID}, {"pre", PX__F_CLOSES_P},
    {"nav", PX__F_CLOSES_P}, {"dir", PX__F_CLOSES_P}, {"xmp", PX__F_RAW}, {NULL, 0}
};
static const px__tagdef px__tags4[] = {
    {"link", PX__F_VOID}, {"meta", PX__F_VOID}, {"area", PX__F_VOID}, {"base", PX__F_VOID}, {"form", PX__F_CLOSES_P},
    {"main", PX__F_CLOSES_P}, {"menu", PX__F_CLOSES_P}, {NULL, 0}
};
static const px__tagdef px__tags5[] = {
    {"input", PX__F_VOID}, {"embed", PX__F_VOID}, {"param", PX__F_VOID}, {"track", PX__F_VOID}, {"frame", PX__F_VOID},
    {"style", PX__F_RAW}, {"table", PX__F_CLOSES_P}, {"aside", PX__F_CLOSES_P}, {"thead", PX__T_THEAD},
    {"tbody", PX__T_TBODY}, {"tfoot", PX__T_TFOOT}, {"title", PX__F_RCDATA}, {NULL, 0}
};
static const px__tagdef px__tags6[] = {
    {"source", PX__F_VOID}, {"keygen", PX__F_VOID}, {"script", PX__F_RAW}, {"iframe", PX__F_RAW},
    {"option", PX__T_OPTION}, {"center", PX__F_CLOSES_P}, {"dialog", PX__F_CLOSES_P}, {"figure", PX__F_CLOSES_P},
    {"footer", PX__F_CLOSES_P}, {"header", PX__F_CLOSES_P}, {"hgroup", PX__F_CLOSES_P}, {NULL, 0}
};
static const px__tagdef px__tags7[] = {
    {"isindex", PX__F_VOID}, {"bgsound", PX__F_VOID}, {"address", PX__F_CLOSES_P}, {"article", PX__F_CLOSES_P},
    {"details", PX__F_CLOSES_P}, {"section", PX__F_CLOSES_P}, {"noembed", PX__F_RAW}, {NULL, 0}
};
static const px__tagdef px__tags8[] = {
    {"basefont", PX__F_VOID}, {"textarea", PX__F_RCDATA}, {"optgroup", PX__T_OPTGROUP}, {"fieldset", PX__F_CLOSES_P},
    {"noframes", PX__F_RAW}, {NULL, 0}
};
static const px__tagdef px__tags10[] = { {"blockquote", PX__F_CLOSES_P}, {"figcaption", PX__F_CLOSES_P}, {NULL, 0} };
static const px__tagdef *const px__tags[11] = {
    NULL, px__tags1, px__tags2, px__tags3, px__tags4, px__tags5, px__tags6, px__tags7, px__tags8, NULL, px__tags10
};

static int px__tag(const char *name, size_t n) {
    if (n > 10 || !px__tags[n]) return 0;
    for (const px__tagdef *t = px__tags[n]; t->name; t++)
        if (t->name[0] == name[0] && memcmp(t->name, name, n) == 0) return t->what;
    return 0;
}

/* an HTML start tag (what): whether it ends the innermost open element (open) */
static int px__implied(int open, int what) {
    int t = what & 0xFF;
    switch (open & 0xFF) {
        case PX__T_P: return (what & PX__F_CLOSES_P) != 0;
        case PX__T_LI: return t == PX__T_LI;
        case PX__T_DT: case PX__T_DD: return t == PX__T_DT || t == PX__T_DD;
        case PX__T_TD: case PX__T_TH: return t >= PX__T_TD && t <= PX__T_TFOOT;
        case PX__T_TR: return t >= PX__T_TR && t <= PX__T_TFOOT;
        case PX__T_THEAD: case PX__T_TBODY: case PX__T_TFOOT: return t >= PX__T_THEAD && t <= PX__T_TFOOT;
        case PX__T_OPTION: return t == PX__T_OPTION || t == PX__T_OPTGROUP;
        case PX__T_OPTGROUP: return t == PX__T_OPTGROUP;
    }
    return 0;
}

/* (a block of memory the document owns - for a text that grows, decoded) */
static char *px__spill(px__parser *P, size_t n) {
    void **b = (void **)PX_MALLOC(sizeof(void *) + n);
    if (!b) return NULL;
    b[0] = P->spilled;
    P->spilled = b;
    return (char *)(b + 1);
}

/* text from p - entities resolved, in place - up to `stop` (or, if stop is
 * '<', up to markup): where it ends (where it starts: *value - its length:
 * *len); attr: an XML attribute value - its tabs & line breaks, spaces */
static char *px__decode(px__parser *P, char *p, char stop, size_t *len, char **after, int attr, char **value) {
    char *start = p, *w = p, *end = P->end;
    int spilled = 0;
    for (;;) {
        /* (a run of nothing special) */
        while (end - p >= 8) {
            uint64_t v;
            memcpy(&v, p, 8);
            if (px__has(v, (uint8_t)stop) | px__has(v, '&') | px__has(v, '\r')) break;
            if (attr && (px__has(v, '\t') | px__has(v, '\n'))) break;
            if (w != p) memmove(w, p, 8);
            p += 8;
            w += 8;
        }
        while (p < end && *p != stop && *p != '&') {
            char c = *p++;
            /* (line breaks: \r\n & \r are \n - & in XML attributes, all of
             * them & tabs are spaces) */
            if (c == '\r') {
                if (p < end && *p == '\n') p++;
                c = '\n';
            }
            if (attr && (c == '\t' || c == '\n')) c = ' ';
            *w++ = c;
        }
        if (p >= end) break;
        if (*p == '&') {
            char *q = p + 1, *name = q;
            char buf[16];
            size_t n = 0;
            while (q < end && q - name < 40 && *q != ';' && (PX__NAME(*q) || *q == '#')) q++;
            if (q < end && *q == ';' && q > name) n = px_entity(name, (size_t)(q - name), P->html, buf);
            if (n) {
                if (!spilled && w + n > q + 1) {
                    /* (longer than what it's written as - &nGt; is 6 bytes
                     * - & nothing's shrunk so far: the rest of this text, in
                     * a block of its own) */
                    char *r = p, *runEnd = end;
                    if (stop == '<') {
                        for (;;) {
                            r = (char *)memchr(r, '<', (size_t)(end - r));
                            if (!r) break;
                            char c = r + 1 < end ? r[1] : 0;
                            if (PX__START(c) || c == '/' || c == '!' || c == '?') { runEnd = r; break; }
                            r++;
                        }
                    }
                    char *b = px__spill(P, (size_t)(w - start) + 2 * (size_t)(runEnd - p) + 8);
                    if (!b) { px__fail(P, p, "out of memory"); return NULL; }
                    memcpy(b, start, (size_t)(w - start));
                    w = b + (w - start);
                    start = b;
                    spilled = 1;
                }
                memcpy(w, buf, n);
                w += n;
                p = q + 1;
                continue;
            }
            if (!P->lenient) {
                px__fail(P, p, q < end && *q == ';' && q > name ? "unknown entity" : "bad entity");
                return NULL;
            }
            *w++ = *p++;
            continue;
        }
        /* stop: a '<' that starts no markup - text, if lenient */
        if (stop == '<') {
            char c = p + 1 < end ? p[1] : 0;
            if (PX__START(c) || c == '/' || c == '!' || c == '?') break;
            if (!P->lenient) { px__fail(P, p, "bad character after <"); return NULL; }
            *w++ = *p++;
            continue;
        }
        break;
    }
    *len = (size_t)(w - start);
    *after = p;
    *value = start;
    return w;
}

/* a text node (from p): where it ends */
static char *px__text(px__parser *P, char *p) {
    size_t len;
    char *after, *start;
    char *w = px__decode(P, p, '<', &len, &after, 0, &start);
    if (!w) return NULL;
    int blank = 1;
    for (size_t i = 0; i < len; i++) if (!PX__SPACE(start[i])) { blank = 0; break; }
    if (!blank && P->depth == 1 && !P->lenient) { px__fail(P, start, "text outside the root element"); return NULL; }
    if (blank && ((P->flags & PX_TRIM) || P->depth == 1)) return after;
    uint32_t i = px__add(P, PX_TEXT, 1);
    if (i == PX__NONE) return NULL;
    P->nodes[i].value = start;
    P->nodes[i].vlen = (uint32_t)len;
    /* (the terminating NUL: right where it ends - if that's the '<' after it,
     * it's been seen already) */
    *w = 0;
    return after < P->end ? after : P->end;
}

/* p: right after "<" - a name: its length (lowercased, in HTML) */
static size_t px__name(px__parser *P, char *p) {
    char *q = p;
    if (P->html) {
        while (q < P->end && !PX__SPACE(*q) && *q != '/' && *q != '>' && *q != '=') q++;
        px__lower(p, (size_t)(q - p));
    } else {
        while (q < P->end && PX__NAME(*q)) q++;
    }
    return (size_t)(q - p);
}

static char *px__skip(px__parser *P, char *p) {
    while (p < P->end && PX__SPACE(*p)) p++;
    return p;
}

/* from p: where `what` is next (NULL: nowhere) */
static char *px__find(px__parser *P, char *p, const char *what, size_t n) {
    while (P->end - p >= (ptrdiff_t)n) {
        char *q = (char *)memchr(p, what[0], (size_t)(P->end - p) - n + 1);
        if (!q) return NULL;
        if (memcmp(q, what, n) == 0) return q;
        p = q + 1;
    }
    return NULL;
}

static int px__ci(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x + 32);
        if (y >= 'A' && y <= 'Z') y = (char)(y + 32);
        if (x != y) return 0;
    }
    return 1;
}

/* (a value as it is - but its \r\n & \r, \n: its new length) */
static uint32_t px__lines(char *s, size_t n) {
    char *r = (char *)memchr(s, '\r', n), *w, *end = s + n;
    if (!r) return (uint32_t)n;
    for (w = r; r < end; ) {
        char c = *r++;
        if (c == '\r') { if (r < end && *r == '\n') r++; c = '\n'; }
        *w++ = c;
    }
    return (uint32_t)(w - s);
}

/* <!-- ... -->, <![CDATA[ ... ]]>, <!DOCTYPE ...>, <!...> (p: after "<!") */
static char *px__bang(px__parser *P, char *p) {
    char *end = P->end;
    if (end - p >= 2 && p[0] == '-' && p[1] == '-') {
        char *s = p + 2, *e = px__find(P, s, "-->", 3);
        if (!e) {
            if (!P->lenient) { px__fail(P, p - 2, "unterminated comment"); return NULL; }
            e = end;
        }
        uint32_t i = px__add(P, PX_COMMENT, 1);
        if (i == PX__NONE) return NULL;
        P->nodes[i].value = s;
        P->nodes[i].vlen = px__lines(s, (size_t)(e - s));
        s[P->nodes[i].vlen] = 0;
        return e + 3 < end ? e + 3 : end;
    }
    if (end - p >= 7 && memcmp(p, "[CDATA[", 7) == 0) {
        char *s = p + 7, *e = px__find(P, s, "]]>", 3);
        if (!e) {
            if (!P->lenient) { px__fail(P, p - 2, "unterminated CDATA"); return NULL; }
            e = end;
        }
        if (P->depth == 1 && !P->lenient) { px__fail(P, p - 2, "text outside the root element"); return NULL; }
        uint32_t i = px__add(P, PX_CDATA, 1);
        if (i == PX__NONE) return NULL;
        P->nodes[i].value = s;
        P->nodes[i].vlen = px__lines(s, (size_t)(e - s));
        s[P->nodes[i].vlen] = 0;
        return e + 3 < end ? e + 3 : end;
    }
    if (end - p >= 7 && px__ci(p, "DOCTYPE", 7)) {
        /* (up to its '>' - past any [internal subset] & "quoted" text) */
        char *s = px__skip(P, p + 7), *e = s;
        int bracket = 0;
        char quote = 0;
        while (e < end) {
            char c = *e;
            if (quote) { if (c == quote) quote = 0; }
            else if (c == '"' || c == '\'') quote = c;
            else if (c == '<' && bracket > 0 && ((end - e >= 4 && memcmp(e, "<!--", 4) == 0) || (end - e >= 2 && e[1] == '?'))) {
                /* (a comment, or a <?...?>: whatever's in it doesn't count) */
                char *z = e[1] == '!' ? px__find(P, e + 4, "-->", 3) : px__find(P, e + 2, "?>", 2);
                e = z ? z + (e[1] == '!' ? 3 : 2) : end;
                continue;
            }
            else if (c == '[') bracket++;
            else if (c == ']') bracket--;
            else if (c == '>' && bracket <= 0) break;
            e++;
        }
        if (e >= end && !P->lenient) { px__fail(P, p - 2, "unterminated DOCTYPE"); return NULL; }
        if (P->hadRoot && !P->lenient) { px__fail(P, p - 2, "DOCTYPE after the root element"); return NULL; }
        char *t = e;
        while (t > s && PX__SPACE(t[-1])) t--;
        uint32_t i = px__add(P, PX_DOCTYPE, 1);
        if (i == PX__NONE) return NULL;
        P->nodes[i].value = s;
        P->nodes[i].vlen = px__lines(s, (size_t)(t - s));
        s[P->nodes[i].vlen] = 0;
        return e + 1 < end ? e + 1 : end;
    }
    /* anything else: an error - or (lenient) a comment, up to '>' */
    if (!P->lenient) { px__fail(P, p - 2, "bad markup after <!"); return NULL; }
    char *e = (char *)memchr(p, '>', (size_t)(end - p));
    if (!e) e = end;
    uint32_t i = px__add(P, PX_COMMENT, 1);
    if (i == PX__NONE) return NULL;
    P->nodes[i].value = p;
    P->nodes[i].vlen = px__lines(p, (size_t)(e - p));
    p[P->nodes[i].vlen] = 0;
    return e + 1 < end ? e + 1 : end;
}

/* <?target data?> (p: after "<?") */
static char *px__pi(px__parser *P, char *p) {
    char *end = P->end;
    size_t n = 0;
    while (p + n < end && PX__NAME(p[n])) n++;
    if (n == 0 || !PX__START(p[0])) {
        if (!P->lenient) { px__fail(P, p - 2, "bad processing instruction"); return NULL; }
    }
    char *s = px__skip(P, p + n), *e = P->noPiEnd ? NULL : px__find(P, s, "?>", 2), *after;
    P->noPiEnd = !e;
    if (e) after = e + 2;
    else {
        if (!P->lenient) { px__fail(P, p - 2, "unterminated processing instruction"); return NULL; }
        e = (char *)memchr(s, '>', (size_t)(end - s));
        if (!e) e = end;
        after = e + 1 < end ? e + 1 : end;
    }
    char *t = e;
    while (t > s && PX__SPACE(t[-1])) t--;
    if (s == p + n && t > s) {
        /* <?x"y"?>: nothing between the name & the rest - all of it, the value */
        if (!P->lenient) { px__fail(P, p + n, "bad processing instruction"); return NULL; }
        n = 0;
        s = p;
    }
    uint32_t i = px__add(P, PX_PI, 1);
    if (i == PX__NONE) return NULL;
    P->nodes[i].name = n ? p : "";
    P->nodes[i].nlen = (uint32_t)n;
    P->nodes[i].value = t > s ? s : "";
    P->nodes[i].vlen = px__lines(s, (size_t)(t - s));
    /* (NULs: the value's end - & the name's, on the whitespace after it, or
     * - with no value - on the value's end too) */
    *t = 0;
    s[P->nodes[i].vlen] = 0;
    if (n && s > p + n) p[n] = 0;
    return after;
}

/* </name> (p: after "</") */
static char *px__end_tag(px__parser *P, char *p) {
    char *end = P->end;
    size_t n = px__name(P, p);
    char *q = px__skip(P, p + n);
    if (q >= end || *q != '>') {
        if (!P->lenient) { px__fail(P, q, "> expected"); return NULL; }
        q = (char *)memchr(q, '>', (size_t)(end - q));
        if (!q) q = end - 1;
    }
    /* the innermost element with that name: closed (& everything in it) */
    size_t d = P->depth;
    int found = 0;
    while (d > 1) {
        px_node *e = &P->nodes[P->stack[d - 1].index];
        if (e->nlen == n && memcmp(e->name, p, n) == 0) { found = 1; break; }
        if (!P->lenient) break;
        d--;
    }
    if (!found) {
        if (!P->lenient) {
            px__fail(P, p - 2, P->depth > 1 ? "mismatched end tag" : "end tag without a start tag");
            return NULL;
        }
        /* (no such element open: ignored) */
        return q + 1;
    }
    while (P->depth >= d) px__close(P);
    return q + 1;
}

/* (an element's raw text - <script>, <style> - or text without tags -
 * <textarea>, <title>: up to its end tag) */
static char *px__raw_text(px__parser *P, char *p, const char *name, size_t n, int decode) {
    char *end = P->end, *e = p;
    for (;;) {
        e = (char *)memchr(e, '<', (size_t)(end - e));
        if (!e) { e = end; break; }
        if (end - e >= (ptrdiff_t)n + 2 && e[1] == '/' && px__ci(e + 2, name, n) &&
            (e + 2 + n >= end || PX__SPACE(e[2 + n]) || e[2 + n] == '>' || e[2 + n] == '/')) break;
        e++;
    }
    if (e > p) {
        size_t len = (size_t)(e - p);
        char *w = e;
        if (!decode) {
            len = px__lines(p, len);
            w = p + len;
        } else {
            /* (entities resolved: as text, but up to e only) */
            char *saved = P->end, *after;
            P->end = e;
            w = px__decode(P, p, '\0', &len, &after, 0, &p);
            P->end = saved;
            if (!w) return NULL;
        }
        if (!(P->flags & PX_TRIM) || len) {
            uint32_t i = px__add(P, PX_TEXT, 1);
            if (i == PX__NONE) return NULL;
            P->nodes[i].value = p;
            P->nodes[i].vlen = (uint32_t)len;
        }
        /* (its NUL: on the '<' of the end tag - or past it, if decoded) */
        *w = 0;
    }
    if (e >= end) { px__close(P); return end; }
    char *q = (char *)memchr(e, '>', (size_t)(end - e));
    px__close(P);
    return q ? q + 1 : end;
}

/* <name attributes...> (p: after "<") */
/* attributes: by name (& then, by where they are) */
static int px__by_name(const void *a, const void *b) {
    const px_node *x = *(const px_node *const *)a, *y = *(const px_node *const *)b;
    int c;
    if (x->nlen != y->nlen) return x->nlen < y->nlen ? -1 : 1;
    c = memcmp(x->name, y->name, x->nlen);
    return c ? c : x < y ? -1 : x > y;
}
/* is any of them there twice? Sorted: a lot of them, one by one, would take forever */
static int px__twice(px__parser *P, uint32_t first, uint32_t count) {
    const px_node **all = (const px_node **)PX_MALLOC(count * sizeof *all), *found = NULL;
    if (!all) { px__fail(P, P->p, "out of memory"); return 1; }
    for (uint32_t i = 0; i < count; i++) all[i] = &P->nodes[first + i];
    qsort((void *)all, count, sizeof *all, px__by_name);
    for (uint32_t i = 1; i < count; i++)
        if (all[i]->nlen == all[i - 1]->nlen && memcmp(all[i]->name, all[i - 1]->name, all[i]->nlen) == 0 && (!found || all[i] < found)) found = all[i];
    if (found) px__fail(P, found->name, "duplicate attribute");
    PX_FREE((void *)all);
    return found != NULL;
}

#define PX__FEW_ATTRIBUTES 32

static char *px__start_tag(px__parser *P, char *p) {
    char *end = P->end;
    size_t n = px__name(P, p);
    char *name = p;
    int what = 0;
    p += n;
    if (P->html) {
        /* (the ends HTML implies: a <li> ends the <li> before it...) */
        what = px__tag(name, n);
        while (P->depth > 1 && px__implied(P->stack[P->depth - 1].what, what)) px__close(P);
    } else if (P->depth == 1) {
        if (P->hadRoot && !P->lenient) { px__fail(P, name - 1, "a second root element"); return NULL; }
    }
    if (P->depth == 1) P->hadRoot = 1;
    uint32_t idx = px__add(P, PX_ELEMENT, 1);
    if (idx == PX__NONE) return NULL;
    P->nodes[idx].name = name;
    P->nodes[idx].nlen = (uint32_t)n;
    uint32_t attrs = 0, lastAttr = PX__NONE;
    int selfClosing = 0, spaced = 1;
    for (;;) {
        char c = p < end ? *p : 0;
        if (PX__SPACE(c)) {
            /* (whitespace: written over - the NUL of whatever ends there) */
            *p++ = 0;
            p = px__skip(P, p);
            spaced = 1;
            continue;
        }
        if (c == '>') { *p++ = 0; break; }
        if (c == '/' && p + 1 < end && p[1] == '>') { *p = 0; p += 2; selfClosing = 1; break; }
        if (c == 0 && p >= end) {
            if (!P->lenient) { px__fail(P, name - 1, "unterminated start tag"); return NULL; }
            break;
        }
        if (c == '/' && P->lenient) { *p++ = 0; continue; }
        /* an attribute */
        if (!spaced && !P->lenient) { px__fail(P, p, "whitespace expected between attributes"); return NULL; }
        spaced = 0;
        char *an = p;
        if (P->html) {
            while (p < end && !PX__SPACE(*p) && *p != '/' && *p != '>' && *p != '=') p++;
            px__lower(an, (size_t)(p - an));
        } else {
            if (!PX__START(*p)) {
                if (!P->lenient) { px__fail(P, p, "bad attribute name"); return NULL; }
                *p++ = 0;
                continue;
            }
            while (p < end && PX__NAME(*p)) p++;
        }
        size_t anl = (size_t)(p - an);
        char *q = px__skip(P, p);
        const char *value = "";
        size_t vlen = 0;
        if (q < end && *q == '=') {
            *p = 0;     /* (the name's NUL: on the space or the '=' after it) */
            q = px__skip(P, q + 1);
            if (q < end && (*q == '"' || *q == '\'')) {
                char quote = *q, *after;
                char *saved = P->end;
                char *e = (char *)memchr(q + 1, quote, (size_t)(end - q - 1));
                if (!e) {
                    if (!P->lenient) { px__fail(P, q, "unterminated attribute value"); return NULL; }
                    e = end;
                }
                if (!P->lenient && memchr(q + 1, '<', (size_t)(e - q - 1))) { px__fail(P, q, "< in an attribute value"); return NULL; }
                P->end = e;
                char *v;
                char *w = px__decode(P, q + 1, '\0', &vlen, &after, !P->html, &v);
                P->end = saved;
                if (!w) return NULL;
                value = v;
                *w = 0;
                p = e < end ? e + 1 : end;
            } else if (P->lenient) {
                /* unquoted: up to whitespace or '>' */
                char *s = q, *after;
                while (q < end && !PX__SPACE(*q) && *q != '>') q++;
                /* (<a href=x/>: the / belongs to the value - as browsers do) */
                char *saved = P->end;
                P->end = q;
                char *v;
                char *w = px__decode(P, s, '\0', &vlen, &after, !P->html, &v);
                P->end = saved;
                if (!w) return NULL;
                value = v;
                p = q;
                /* (its NUL: on what's after it - whitespace or '>', written
                 * over by the loop - unless it's been decoded shorter) */
                if (v != s || w < q) *w = 0;
            } else {
                px__fail(P, q, "attribute value expected");
                return NULL;
            }
        } else {
            if (!P->lenient) { px__fail(P, q, "= expected"); return NULL; }
            /* (no value: an empty one - its name's NUL, on what's after it:
             * whitespace here, or whatever the loop writes over next) */
            if (p < end && PX__SPACE(*p)) *p = 0;
            p = q;
        }
        {
            uint32_t a = px__add(P, PX_ATTRIBUTE, 0);
            if (a == PX__NONE) return NULL;
            P->nodes[a].name = an; P->nodes[a].nlen = (uint32_t)anl;
            P->nodes[a].value = value; P->nodes[a].vlen = (uint32_t)vlen;
            attrs++; lastAttr = a;
            if (attrs > 0xFFFF) { px__fail(P, name, "too many attributes"); return NULL; }
            /* (the same name twice: not well-formed - more than a few: all at once, below) */
            if (!P->lenient && attrs <= PX__FEW_ATTRIBUTES) {
                for (uint32_t k = idx + 1; k < a; k++)
                    if (P->nodes[k].nlen == anl && memcmp(P->nodes[k].name, an, anl) == 0) {
                        px__fail(P, an, "duplicate attribute");
                        return NULL;
                    }
            }
        }
    }
    if (!P->lenient && attrs > PX__FEW_ATTRIBUTES && px__twice(P, idx + 1, attrs)) return NULL;
    if (lastAttr != PX__NONE) P->nodes[lastAttr].last = 1;
    P->nodes[idx].attrs = (uint16_t)attrs;
    /* (the name's NUL: unless the name ran right into the tag's end, it's on
     * whitespace - written above; if not, on the '>' or the "/>") */
    if (!px__open_element(P, idx)) return NULL;
    P->stack[P->depth - 1].what = what;
    if (selfClosing || (what & PX__F_VOID)) {
        px__close(P);
        return p;
    }
    if (what & PX__F_RAW) return px__raw_text(P, p, name, n, 0);
    if (what & PX__F_RCDATA) return px__raw_text(P, p, name, n, 1);
    return p;
}

static void px__unspill(void *b) {
    while (b) {
        void *next = *(void **)b;
        PX_FREE(b);
        b = next;
    }
}

static px_doc *px__run(px__parser *P, char *text, size_t len, char *owned) {
    px_doc *doc = (px_doc *)PX_MALLOC(sizeof(px_doc));
    P->text = P->p = text;
    P->end = text + len;
    text[len] = 0;
    P->html = (P->flags & PX_HTML) == PX_HTML;
    P->lenient = (P->flags & PX_LENIENT) != 0;
    P->cap = len / 24 + 16;
    P->nodes = (px_node *)PX_MALLOC(P->cap * sizeof(px_node));
    P->scap = 64;
    P->stack = (px__open *)PX_MALLOC(P->scap * sizeof(px__open));
    if (!doc || !P->nodes || !P->stack) {
        px__fail(P, text, "out of memory");
        goto fail;
    }
    /* the document: everything in it */
    P->count = 1;
    memset(&P->nodes[0], 0, sizeof(px_node));
    P->nodes[0].type = PX_DOCUMENT;
    P->stack[0].index = 0;
    P->stack[0].lastChild = PX__NONE;
    P->stack[0].children = 0;
    P->depth = 1;
    {
        char *p = text, *end = P->end;
        /* (a byte order mark: skipped) */
        if (end - p >= 3 && (uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB && (uint8_t)p[2] == 0xBF) p += 3;
        while (p && p < end) {
            P->p = p;
            char c = p + 1 < end ? p[1] : 0;
            if (*p != '<' || !(PX__START(c) || c == '/' || c == '!' || c == '?')) {
                /* text - up to markup (whose '<' may now be its NUL) */
                p = px__text(P, p);
                if (!p || p >= end) break;
                c = p + 1 < end ? p[1] : 0;
            }
            if (PX__START(c)) p = px__start_tag(P, p + 1);
            else if (c == '/') p = px__end_tag(P, p + 2);
            else if (c == '!') p = px__bang(P, p + 2);
            else p = px__pi(P, p + 2);
        }
        if (!p) goto fail;
    }
    if (P->depth > 1) {
        if (!P->lenient) {
            px__fail(P, P->nodes[P->stack[P->depth - 1].index].name - 1, "unclosed element");
            goto fail;
        }
        while (P->depth > 1) px__close(P);
    }
    if (!P->hadRoot && !P->lenient) { px__fail(P, P->end, "no root element"); goto fail; }
    px__close(P);
    doc->nodes = P->nodes;
    doc->count = P->count;
    doc->owned = owned;
    doc->spilled = P->spilled;
    PX_FREE(P->stack);
    return doc;
fail:
    px__unspill(P->spilled);
    PX_FREE(doc);
    PX_FREE(P->nodes);
    PX_FREE(P->stack);
    PX_FREE(owned);
    return NULL;
}

PX_DEF px_doc *px_parse(const char *text, size_t len, unsigned flags, px_error *err) {
    px__parser P;
    memset(&P, 0, sizeof P);
    if (len == (size_t)-1) len = strlen(text);
    P.flags = flags;
    P.err = err;
    P.original = text;
    if (err) memset(err, 0, sizeof *err);
    char *copy = (char *)PX_MALLOC(len + 8);
    if (!copy) { if (err) err->msg = "out of memory"; return NULL; }
    memcpy(copy, text, len);
    memset(copy + len, 0, 8);
    return px__run(&P, copy, len, copy);
}

PX_DEF px_doc *px_parse_insitu(char *text, size_t len, unsigned flags, px_error *err) {
    px__parser P;
    memset(&P, 0, sizeof P);
    if (len == (size_t)-1) len = strlen(text);
    P.flags = flags;
    P.err = err;
    if (err) memset(err, 0, sizeof *err);
    return px__run(&P, text, len, NULL);
}

PX_DEF void px_free(px_doc *doc) {
    if (!doc) return;
    px__unspill(doc->spilled);
    PX_FREE(doc->nodes);
    PX_FREE(doc->owned);
    PX_FREE(doc);
}

PX_DEF const px_node *px_root(const px_doc *doc) { return doc ? &doc->nodes[0] : NULL; }
PX_DEF size_t px_node_count(const px_doc *doc) { return doc ? doc->count : 0; }
PX_DEF px_type px_type_of(const px_node *n) { return n ? (px_type)n->type : (px_type)0; }

PX_DEF const char *px_name(const px_node *n, size_t *len) {
    if (!n || !(n->type == PX_ELEMENT || n->type == PX_ATTRIBUTE || n->type == PX_PI)) { if (len) *len = 0; return NULL; }
    if (len) *len = n->nlen;
    return n->name;
}

PX_DEF const char *px_value(const px_node *n, size_t *len) {
    if (!n || n->type == PX_ELEMENT || n->type == PX_DOCUMENT) { if (len) *len = 0; return NULL; }
    if (len) *len = n->vlen;
    return n->value;
}

PX_DEF const px_node *px_child(const px_node *n) {
    if (!n || (n->type != PX_ELEMENT && n->type != PX_DOCUMENT)) return NULL;
    if (n->span <= 1u + n->attrs) return NULL;
    return n + 1 + n->attrs;
}

PX_DEF const px_node *px_next(const px_node *n) {
    if (!n || n->last || n->type == PX_DOCUMENT) return NULL;
    return n + n->span;
}

PX_DEF size_t px_len(const px_node *n) {
    return n && (n->type == PX_ELEMENT || n->type == PX_DOCUMENT) ? n->vlen : 0;
}

PX_DEF const px_node *px_attributes(const px_node *n) {
    return n && n->type == PX_ELEMENT && n->attrs ? n + 1 : NULL;
}

PX_DEF size_t px_attribute_count(const px_node *n) {
    return n && n->type == PX_ELEMENT ? n->attrs : 0;
}

PX_DEF const char *px_attr(const px_node *n, const char *name, size_t len, size_t *vlen) {
    if (len == (size_t)-1) len = strlen(name);
    for (const px_node *a = px_attributes(n); a; a = px_next(a)) {
        if (a->nlen == len && memcmp(a->name, name, len) == 0) {
            if (vlen) *vlen = a->vlen;
            return a->value;
        }
    }
    if (vlen) *vlen = 0;
    return NULL;
}

PX_DEF const px_node *px_element(const px_node *n, const char *name, size_t len) {
    if (name && len == (size_t)-1) len = strlen(name);
    for (const px_node *c = px_child(n); c; c = px_next(c)) {
        if (c->type != PX_ELEMENT) continue;
        if (!name || (c->nlen == len && memcmp(c->name, name, len) == 0)) return c;
    }
    return NULL;
}

/*----------------------------------------------------------------------------
 * Writing
 *--------------------------------------------------------------------------*/

static int px__room(px_writer *w, size_t more) {
    if (w->failed) return 0;
    if (w->len + more + 1 <= w->cap) return 1;
    size_t cap = w->cap ? w->cap : 1024;
    while (cap < w->len + more + 1) cap *= 2;
    char *b = (char *)PX_REALLOC(w->buf, cap);
    if (!b) { w->failed = 1; return 0; }
    w->buf = b;
    w->cap = cap;
    return 1;
}

PX__INLINE void px__put(px_writer *w, const char *s, size_t n) {
    if (px__room(w, n)) { memcpy(w->buf + w->len, s, n); w->len += n; }
}

PX__INLINE void px__putc(px_writer *w, char c) {
    if (px__room(w, 1)) w->buf[w->len++] = c;
}

/* (escaped: & < > - & " ', with PX__QUOTES; 8 bytes at a time. Line breaks &
 * tabs: reading would change them - a \r, anywhere: PX__RETURNS; all of them,
 * in an XML attribute: PX__BREAKS) */
enum { PX__QUOTES = 1, PX__RETURNS = 2, PX__BREAKS = 4 };
static void px__escaped(px_writer *w, const char *s, size_t n, int what) {
    int quotes = what & PX__QUOTES, returns = what & PX__RETURNS, breaks = what & PX__BREAKS;
    size_t i = 0, from = 0;
    while (i < n) {
        if (n - i >= 8) {
            uint64_t v;
            memcpy(&v, s + i, 8);
            uint64_t m = px__has(v, '&') | px__has(v, '<') | px__has(v, '>');
            if (quotes) m |= px__has(v, '"') | px__has(v, '\'');
            if (returns) m |= px__has(v, '\r');
            if (breaks) m |= px__has(v, '\n') | px__has(v, '\t');
            if (!m) { i += 8; continue; }
        }
        const char *rep = NULL;
        switch (s[i]) {
            case '&': rep = "&amp;"; break;
            case '<': rep = "&lt;"; break;
            case '>': rep = "&gt;"; break;
            case '"': if (quotes) rep = "&quot;"; break;
            case '\'': if (quotes) rep = "&apos;"; break;
            case '\r': if (returns) rep = "&#13;"; break;
            case '\n': if (breaks) rep = "&#10;"; break;
            case '\t': if (breaks) rep = "&#9;"; break;
        }
        if (rep) {
            px__put(w, s + from, i - from);
            px__put(w, rep, strlen(rep));
            from = i + 1;
        }
        i++;
    }
    px__put(w, s + from, n - from);
}

PX_DEF void px_writer_init(px_writer *w, int indent, unsigned flags) {
    memset(w, 0, sizeof *w);
    w->indent = indent < 0 ? 0 : indent;
    w->flags = flags;
}

PX_DEF void px_writer_reset(px_writer *w) {
    PX_FREE(w->buf);
    PX_FREE(w->names);
    PX_FREE(w->stack);
    px_writer_init(w, w->indent, w->flags);
}

/* (the start tag's '>', if it's still owed) */
static void px__finish_tag(px_writer *w) {
    if (w->tagOpen) {
        px__putc(w, '>');
        w->tagOpen = 0;
    }
}

/* (a new line & indentation - when pretty, outside inline content) */
static void px__newline(px_writer *w, size_t depth) {
    if (!w->indent) return;
    if (w->depth && w->stack[w->depth - 1].inline_) return;
    if (w->len == 0) return;
    if (px__room(w, 1 + depth * (size_t)w->indent)) {
        w->buf[w->len++] = '\n';
        memset(w->buf + w->len, ' ', depth * (size_t)w->indent);
        w->len += depth * (size_t)w->indent;
    }
}

/* (something in the innermost element: it's not empty) */
static void px__content(px_writer *w) {
    px__finish_tag(w);
    if (w->depth) w->stack[w->depth - 1].empty = 0;
}

PX_DEF void px_begin(px_writer *w, const char *name, size_t len) {
    if (len == (size_t)-1) len = strlen(name);
    px__content(w);
    px__newline(w, w->depth);
    if (w->depth == w->scap) {
        size_t cap = w->scap ? w->scap * 2 : 32;
        px__wopen *s = (px__wopen *)PX_REALLOC(w->stack, cap * sizeof *s);
        if (!s) { w->failed = 1; return; }
        w->stack = s;
        w->scap = cap;
    }
    if (w->nlen + len > w->ncap) {
        size_t cap = w->ncap ? w->ncap * 2 : 256;
        while (cap < w->nlen + len) cap *= 2;
        char *b = (char *)PX_REALLOC(w->names, cap);
        if (!b) { w->failed = 1; return; }
        w->names = b;
        w->ncap = cap;
    }
    memcpy(w->names + w->nlen, name, len);
    px__wopen *o = &w->stack[w->depth++];
    o->name = w->nlen;
    o->len = len;
    o->inline_ = w->depth > 1 && w->stack[w->depth - 2].inline_;
    o->empty = 1;
    o->raw = (w->flags & PX_W_HTML) && (px__tag(name, len) & PX__F_RAW);
    w->nlen += len;
    px__putc(w, '<');
    px__put(w, name, len);
    w->tagOpen = 1;
}

PX_DEF void px_attribute(px_writer *w, const char *name, size_t nlen, const char *value, size_t vlen) {
    if (nlen == (size_t)-1) nlen = strlen(name);
    if (vlen == (size_t)-1) vlen = strlen(value);
    if (!w->tagOpen) return;
    px__putc(w, ' ');
    px__put(w, name, nlen);
    px__put(w, "=\"", 2);
    px__escaped(w, value, vlen, PX__QUOTES | PX__RETURNS | (w->flags & PX_W_HTML ? 0 : PX__BREAKS));
    px__putc(w, '"');
}

PX_DEF void px_text(px_writer *w, const char *s, size_t len) {
    if (len == (size_t)-1) len = strlen(s);
    px__content(w);
    /* (text: whatever's in this element, from now on, stays as it is) */
    if (w->depth) w->stack[w->depth - 1].inline_ = 1;
    if (w->depth && w->stack[w->depth - 1].raw) px__put(w, s, len);
    else px__escaped(w, s, len, PX__RETURNS);
}

PX_DEF void px_end(px_writer *w) {
    if (!w->depth) return;
    px__wopen *o = &w->stack[w->depth - 1];
    const char *name = w->names + o->name;
    int html = (w->flags & PX_W_HTML) != 0;
    if (w->tagOpen) {
        w->tagOpen = 0;
        if (html && (px__tag(name, o->len) & PX__F_VOID)) px__putc(w, '>');
        else if (html) { px__putc(w, '>'); px__put(w, "</", 2); px__put(w, name, o->len); px__putc(w, '>'); }
        else px__put(w, "/>", 2);
    } else {
        if (!o->empty && !o->inline_) {
            w->depth--;
            px__newline(w, w->depth);
            w->depth++;
        }
        px__put(w, "</", 2);
        px__put(w, name, o->len);
        px__putc(w, '>');
    }
    w->nlen = o->name;
    w->depth--;
}

/* (s - but `end`, in there, would be the end of it: something else, instead) */
static void px__without(px_writer *w, const char *s, size_t len, const char *end, size_t n, const char *instead) {
    size_t i, from = 0;
    for (i = 0; i + n <= len; i++) {
        if (s[i] != end[0] || memcmp(s + i, end, n) != 0) continue;
        px__put(w, s + from, i - from);
        px__put(w, instead, strlen(instead));
        i += n - 1;
        from = i + 1;
    }
    px__put(w, s + from, len - from);
}

PX_DEF void px_cdata(px_writer *w, const char *s, size_t len) {
    if (len == (size_t)-1) len = strlen(s);
    px__content(w);
    if (w->depth) w->stack[w->depth - 1].inline_ = 1;
    px__put(w, "<![CDATA[", 9);
    px__without(w, s, len, "]]>", 3, "]]]]><![CDATA[>");
    px__put(w, "]]>", 3);
}

PX_DEF void px_comment(px_writer *w, const char *s, size_t len) {
    if (len == (size_t)-1) len = strlen(s);
    px__content(w);
    px__newline(w, w->depth);
    px__put(w, "<!--", 4);
    px__without(w, s, len, "-->", 3, "-- >");
    px__put(w, "-->", 3);
}

PX_DEF void px_pi(px_writer *w, const char *target, size_t tlen, const char *data, size_t dlen) {
    if (tlen == (size_t)-1) tlen = strlen(target);
    if (dlen == (size_t)-1) dlen = strlen(data);
    px__content(w);
    px__newline(w, w->depth);
    px__put(w, "<?", 2);
    px__put(w, target, tlen);
    if (dlen) { px__putc(w, ' '); px__without(w, data, dlen, "?>", 2, "? >"); }
    px__put(w, "?>", 2);
}

PX_DEF void px_doctype(px_writer *w, const char *s, size_t len) {
    if (len == (size_t)-1) len = strlen(s);
    px__content(w);
    px__newline(w, w->depth);
    px__put(w, "<!DOCTYPE ", 10);
    px__put(w, s, len);
    px__putc(w, '>');
}

PX_DEF void px_raw(px_writer *w, const char *s, size_t len) {
    if (len == (size_t)-1) len = strlen(s);
    px__content(w);
    px__put(w, s, len);
}

static int px__blank(const px_node *n) {
    for (uint32_t i = 0; i < n->vlen; i++) if (!PX__SPACE(n->value[i])) return 0;
    return 1;
}

PX_DEF void px_write_node(px_writer *w, const px_node *n) {
    /* (no recursion: the tree is flat - where each open element ends, kept) */
    const px_node *ends[PX_MAX_DEPTH + 2];
    size_t depth = 0;
    if (!n) return;
    const px_node *stop = n + n->span;
    const px_node *c = n;
    while (c < stop) {
        while (depth && c >= ends[depth - 1]) { depth--; if (depth || n->type != PX_DOCUMENT) px_end(w); }
        switch (c->type) {
            case PX_DOCUMENT:
                ends[depth++] = c + c->span;
                c++;
                continue;
            case PX_ELEMENT: {
                px_begin(w, c->name, c->nlen);
                if (w->failed) return;
                for (const px_node *a = px_attributes(c); a; a = px_next(a)) px_attribute(w, a->name, a->nlen, a->value, a->vlen);
                /* (pretty: an element with text in it - written as it is) */
                if (w->indent) {
                    for (const px_node *k = px_child(c); k; k = px_next(k))
                        if ((k->type == PX_TEXT && !px__blank(k)) || k->type == PX_CDATA) { w->stack[w->depth - 1].inline_ = 1; break; }
                }
                ends[depth++] = c + c->span;
                c += 1 + c->attrs;
                continue;
            }
            case PX_TEXT:
                if (!(w->indent && px__blank(c) && !(w->depth && w->stack[w->depth - 1].inline_))) px_text(w, c->value, c->vlen);
                break;
            case PX_CDATA: px_cdata(w, c->value, c->vlen); break;
            case PX_COMMENT: px_comment(w, c->value, c->vlen); break;
            case PX_PI: px_pi(w, c->name, c->nlen, c->value, c->vlen); break;
            case PX_DOCTYPE: px_doctype(w, c->value, c->vlen); break;
            case PX_ATTRIBUTE: px_attribute(w, c->name, c->nlen, c->value, c->vlen); break;
        }
        c++;
    }
    while (depth) { depth--; if (depth || n->type != PX_DOCUMENT) px_end(w); }
}

PX_DEF char *px_writer_finish(px_writer *w, size_t *len) {
    char *b;
    px__finish_tag(w);
    if (w->failed || !px__room(w, 0)) {
        px_writer_reset(w);
        if (len) *len = 0;
        return NULL;
    }
    w->buf[w->len] = 0;
    b = w->buf;
    if (len) *len = w->len;
    w->buf = NULL;
    w->len = w->cap = 0;
    PX_FREE(w->names);
    PX_FREE(w->stack);
    w->names = NULL;
    w->stack = NULL;
    w->nlen = w->ncap = w->depth = w->scap = 0;
    return b;
}

PX_DEF char *px_escape(const char *s, size_t len, int quotes, size_t *outlen) {
    px_writer w;
    if (len == (size_t)-1) len = strlen(s);
    px_writer_init(&w, 0, 0);
    px__escaped(&w, s, len, quotes ? PX__QUOTES : 0);
    return px_writer_finish(&w, outlen);
}

#endif /* PX_IMPLEMENTATION */
