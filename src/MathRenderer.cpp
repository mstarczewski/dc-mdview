#include "MathRenderer.h"

#include <QHash>

namespace {

QString mathFontCss(const RenderOptions &o, double factor)
{
    return QStringLiteral("font-family:'STIX Two Math','Cambria Math','DejaVu Serif','Liberation Serif',serif; "
                          "font-size:%1pt;")
        .arg(o.basePt * factor, 0, 'f', 1);
}

const QHash<QString, QString> &symbolMap()
{
    static const QHash<QString, QString> m = {
        // Lowercase Greek
        {QStringLiteral("alpha"), QStringLiteral("\u03B1")},
        {QStringLiteral("beta"), QStringLiteral("\u03B2")},
        {QStringLiteral("gamma"), QStringLiteral("\u03B3")},
        {QStringLiteral("delta"), QStringLiteral("\u03B4")},
        {QStringLiteral("epsilon"), QStringLiteral("\u03F5")},
        {QStringLiteral("varepsilon"), QStringLiteral("\u03B5")},
        {QStringLiteral("zeta"), QStringLiteral("\u03B6")},
        {QStringLiteral("eta"), QStringLiteral("\u03B7")},
        {QStringLiteral("theta"), QStringLiteral("\u03B8")},
        {QStringLiteral("vartheta"), QStringLiteral("\u03D1")},
        {QStringLiteral("iota"), QStringLiteral("\u03B9")},
        {QStringLiteral("kappa"), QStringLiteral("\u03BA")},
        {QStringLiteral("lambda"), QStringLiteral("\u03BB")},
        {QStringLiteral("mu"), QStringLiteral("\u03BC")},
        {QStringLiteral("nu"), QStringLiteral("\u03BD")},
        {QStringLiteral("xi"), QStringLiteral("\u03BE")},
        {QStringLiteral("pi"), QStringLiteral("\u03C0")},
        {QStringLiteral("varpi"), QStringLiteral("\u03D6")},
        {QStringLiteral("rho"), QStringLiteral("\u03C1")},
        {QStringLiteral("varrho"), QStringLiteral("\u03F1")},
        {QStringLiteral("sigma"), QStringLiteral("\u03C3")},
        {QStringLiteral("varsigma"), QStringLiteral("\u03C2")},
        {QStringLiteral("tau"), QStringLiteral("\u03C4")},
        {QStringLiteral("upsilon"), QStringLiteral("\u03C5")},
        {QStringLiteral("phi"), QStringLiteral("\u03D5")},
        {QStringLiteral("varphi"), QStringLiteral("\u03C6")},
        {QStringLiteral("chi"), QStringLiteral("\u03C7")},
        {QStringLiteral("psi"), QStringLiteral("\u03C8")},
        {QStringLiteral("omega"), QStringLiteral("\u03C9")},
        // Uppercase Greek
        {QStringLiteral("Gamma"), QStringLiteral("\u0393")},
        {QStringLiteral("Delta"), QStringLiteral("\u0394")},
        {QStringLiteral("Theta"), QStringLiteral("\u0398")},
        {QStringLiteral("Lambda"), QStringLiteral("\u039B")},
        {QStringLiteral("Xi"), QStringLiteral("\u039E")},
        {QStringLiteral("Pi"), QStringLiteral("\u03A0")},
        {QStringLiteral("Sigma"), QStringLiteral("\u03A3")},
        {QStringLiteral("Upsilon"), QStringLiteral("\u03A5")},
        {QStringLiteral("Phi"), QStringLiteral("\u03A6")},
        {QStringLiteral("Psi"), QStringLiteral("\u03A8")},
        {QStringLiteral("Omega"), QStringLiteral("\u03A9")},
        // Operators & relations
        {QStringLiteral("pm"), QStringLiteral("\u00B1")},
        {QStringLiteral("mp"), QStringLiteral("\u2213")},
        {QStringLiteral("times"), QStringLiteral("\u00D7")},
        {QStringLiteral("cdot"), QStringLiteral("\u22C5")},
        {QStringLiteral("div"), QStringLiteral("\u00F7")},
        {QStringLiteral("ast"), QStringLiteral("\u2217")},
        {QStringLiteral("star"), QStringLiteral("\u22C6")},
        {QStringLiteral("circ"), QStringLiteral("\u2218")},
        {QStringLiteral("bullet"), QStringLiteral("\u2022")},
        {QStringLiteral("oplus"), QStringLiteral("\u2295")},
        {QStringLiteral("otimes"), QStringLiteral("\u2297")},
        {QStringLiteral("le"), QStringLiteral("\u2264")},
        {QStringLiteral("leq"), QStringLiteral("\u2264")},
        {QStringLiteral("ge"), QStringLiteral("\u2265")},
        {QStringLiteral("geq"), QStringLiteral("\u2265")},
        {QStringLiteral("ne"), QStringLiteral("\u2260")},
        {QStringLiteral("neq"), QStringLiteral("\u2260")},
        {QStringLiteral("approx"), QStringLiteral("\u2248")},
        {QStringLiteral("equiv"), QStringLiteral("\u2261")},
        {QStringLiteral("sim"), QStringLiteral("\u223C")},
        {QStringLiteral("simeq"), QStringLiteral("\u2243")},
        {QStringLiteral("cong"), QStringLiteral("\u2245")},
        {QStringLiteral("propto"), QStringLiteral("\u221D")},
        {QStringLiteral("ll"), QStringLiteral("\u226A")},
        {QStringLiteral("gg"), QStringLiteral("\u226B")},
        {QStringLiteral("infty"), QStringLiteral("\u221E")},
        {QStringLiteral("partial"), QStringLiteral("\u2202")},
        {QStringLiteral("nabla"), QStringLiteral("\u2207")},
        {QStringLiteral("forall"), QStringLiteral("\u2200")},
        {QStringLiteral("exists"), QStringLiteral("\u2203")},
        {QStringLiteral("nexists"), QStringLiteral("\u2204")},
        {QStringLiteral("neg"), QStringLiteral("\u00AC")},
        {QStringLiteral("lnot"), QStringLiteral("\u00AC")},
        {QStringLiteral("land"), QStringLiteral("\u2227")},
        {QStringLiteral("lor"), QStringLiteral("\u2228")},
        {QStringLiteral("in"), QStringLiteral("\u2208")},
        {QStringLiteral("notin"), QStringLiteral("\u2209")},
        {QStringLiteral("ni"), QStringLiteral("\u220B")},
        {QStringLiteral("subset"), QStringLiteral("\u2282")},
        {QStringLiteral("subseteq"), QStringLiteral("\u2286")},
        {QStringLiteral("supset"), QStringLiteral("\u2283")},
        {QStringLiteral("supseteq"), QStringLiteral("\u2287")},
        {QStringLiteral("cup"), QStringLiteral("\u222A")},
        {QStringLiteral("cap"), QStringLiteral("\u2229")},
        {QStringLiteral("emptyset"), QStringLiteral("\u2205")},
        {QStringLiteral("varnothing"), QStringLiteral("\u2205")},
        {QStringLiteral("to"), QStringLiteral("\u2192")},
        {QStringLiteral("rightarrow"), QStringLiteral("\u2192")},
        {QStringLiteral("leftarrow"), QStringLiteral("\u2190")},
        {QStringLiteral("leftrightarrow"), QStringLiteral("\u2194")},
        {QStringLiteral("Rightarrow"), QStringLiteral("\u21D2")},
        {QStringLiteral("Leftarrow"), QStringLiteral("\u21D0")},
        {QStringLiteral("Leftrightarrow"), QStringLiteral("\u21D4")},
        {QStringLiteral("implies"), QStringLiteral("\u21D2")},
        {QStringLiteral("iff"), QStringLiteral("\u21D4")},
        {QStringLiteral("mapsto"), QStringLiteral("\u21A6")},
        {QStringLiteral("ldots"), QStringLiteral("\u2026")},
        {QStringLiteral("dots"), QStringLiteral("\u2026")},
        {QStringLiteral("cdots"), QStringLiteral("\u22EF")},
        {QStringLiteral("vdots"), QStringLiteral("\u22EE")},
        {QStringLiteral("ddots"), QStringLiteral("\u22F1")},
        {QStringLiteral("angle"), QStringLiteral("\u2220")},
        {QStringLiteral("perp"), QStringLiteral("\u22A5")},
        {QStringLiteral("parallel"), QStringLiteral("\u2225")},
        {QStringLiteral("triangle"), QStringLiteral("\u25B3")},
        {QStringLiteral("therefore"), QStringLiteral("\u2234")},
        {QStringLiteral("because"), QStringLiteral("\u2235")},
        {QStringLiteral("hbar"), QStringLiteral("\u210F")},
        {QStringLiteral("ell"), QStringLiteral("\u2113")},
        {QStringLiteral("Re"), QStringLiteral("\u211C")},
        {QStringLiteral("Im"), QStringLiteral("\u2111")},
        {QStringLiteral("aleph"), QStringLiteral("\u2135")},
        {QStringLiteral("degree"), QStringLiteral("\u00B0")},
        {QStringLiteral("prime"), QStringLiteral("\u2032")},
        {QStringLiteral("langle"), QStringLiteral("\u27E8")},
        {QStringLiteral("rangle"), QStringLiteral("\u27E9")},
        {QStringLiteral("lfloor"), QStringLiteral("\u230A")},
        {QStringLiteral("rfloor"), QStringLiteral("\u230B")},
        {QStringLiteral("lceil"), QStringLiteral("\u2308")},
        {QStringLiteral("rceil"), QStringLiteral("\u2309")},
        {QStringLiteral("mid"), QStringLiteral(" | ")},
        // Big operators (when used without explicit limits)
        {QStringLiteral("sum"), QStringLiteral("\u2211")},
        {QStringLiteral("prod"), QStringLiteral("\u220F")},
        {QStringLiteral("coprod"), QStringLiteral("\u2210")},
        {QStringLiteral("int"), QStringLiteral("\u222B")},
        {QStringLiteral("iint"), QStringLiteral("\u222C")},
        {QStringLiteral("iiint"), QStringLiteral("\u222D")},
        {QStringLiteral("oint"), QStringLiteral("\u222E")},
        {QStringLiteral("bigcup"), QStringLiteral("\u22C3")},
        {QStringLiteral("bigcap"), QStringLiteral("\u22C2")},
    };
    return m;
}

const QHash<QString, QString> &uprightFunctions()
{
    static const QHash<QString, QString> f = {
        {QStringLiteral("sin"), QStringLiteral("sin")},   {QStringLiteral("cos"), QStringLiteral("cos")},
        {QStringLiteral("tan"), QStringLiteral("tan")},   {QStringLiteral("cot"), QStringLiteral("cot")},
        {QStringLiteral("sec"), QStringLiteral("sec")},   {QStringLiteral("csc"), QStringLiteral("csc")},
        {QStringLiteral("arcsin"), QStringLiteral("arcsin")}, {QStringLiteral("arccos"), QStringLiteral("arccos")},
        {QStringLiteral("arctan"), QStringLiteral("arctan")}, {QStringLiteral("sinh"), QStringLiteral("sinh")},
        {QStringLiteral("cosh"), QStringLiteral("cosh")}, {QStringLiteral("tanh"), QStringLiteral("tanh")},
        {QStringLiteral("log"), QStringLiteral("log")},   {QStringLiteral("ln"), QStringLiteral("ln")},
        {QStringLiteral("exp"), QStringLiteral("exp")},   {QStringLiteral("det"), QStringLiteral("det")},
        {QStringLiteral("lim"), QStringLiteral("lim")},   {QStringLiteral("max"), QStringLiteral("max")},
        {QStringLiteral("min"), QStringLiteral("min")},   {QStringLiteral("sup"), QStringLiteral("sup")},
        {QStringLiteral("inf"), QStringLiteral("inf")},   {QStringLiteral("arg"), QStringLiteral("arg")},
        {QStringLiteral("deg"), QStringLiteral("deg")},   {QStringLiteral("gcd"), QStringLiteral("gcd")},
        {QStringLiteral("mod"), QStringLiteral("mod")},   {QStringLiteral("bmod"), QStringLiteral("mod")},
        {QStringLiteral("pmod"), QStringLiteral("mod")},  {QStringLiteral("ker"), QStringLiteral("ker")},
        {QStringLiteral("dim"), QStringLiteral("dim")},   {QStringLiteral("rank"), QStringLiteral("rank")},
        {QStringLiteral("tr"), QStringLiteral("tr")},     {QStringLiteral("Pr"), QStringLiteral("Pr")},
    };
    return f;
}

QString blackboardChar(QChar c)
{
    switch (c.unicode()) {
    case 'C': return QStringLiteral("\u2102");
    case 'H': return QStringLiteral("\u210D");
    case 'N': return QStringLiteral("\u2115");
    case 'P': return QStringLiteral("\u2119");
    case 'Q': return QStringLiteral("\u211A");
    case 'R': return QStringLiteral("\u211D");
    case 'Z': return QStringLiteral("\u2124");
    default:  return QString(c).toHtmlEscaped();
    }
}

QString toUnicodeSup(const QString &plain)
{
    QString out;
    out.reserve(plain.size());
    for (const QChar c : plain) {
        switch (c.unicode()) {
        case '0': out += u'\u2070'; break;
        case '1': out += u'\u00B9'; break;
        case '2': out += u'\u00B2'; break;
        case '3': out += u'\u00B3'; break;
        case '4': out += u'\u2074'; break;
        case '5': out += u'\u2075'; break;
        case '6': out += u'\u2076'; break;
        case '7': out += u'\u2077'; break;
        case '8': out += u'\u2078'; break;
        case '9': out += u'\u2079'; break;
        case '+': out += u'\u207A'; break;
        case '-': case 0x2212: out += u'\u207B'; break;
        case '=': out += u'\u207C'; break;
        case '(': out += u'\u207D'; break;
        case ')': out += u'\u207E'; break;
        case 'n': out += u'\u207F'; break;
        case 'i': out += u'\u2071'; break;
        default: return {};
        }
    }
    return out;
}

class Parser
{
public:
    Parser(const QString &src, bool display, const RenderOptions &opt)
        : s(src), n(src.size()), display(display), opt(opt)
    {
    }

    QString parseAll()
    {
        return parseSequence(false);
    }

private:
    const QString &s;
    qsizetype n = 0;
    qsizetype i = 0;
    bool display = false;
    int scriptDepth = 0;
    const RenderOptions &opt;

    void skipSpaces()
    {
        while (i < n && s[i].isSpace())
            ++i;
    }

    // Parse a single argument (either `{...}` group or single token).
    QString parseArg(bool upright = false)
    {
        skipSpaces();
        if (i >= n)
            return {};
        if (s[i] == u'{') {
            ++i;
            return parseSequence(true, upright);
        }
        return parseAtom(upright);
    }

    // Parse raw text inside `{...}` without math italicizing (for \text, \mathrm).
    QString parseRawGroup()
    {
        skipSpaces();
        if (i >= n)
            return {};
        if (s[i] != u'{')
            return QString(s[i++]).toHtmlEscaped();
        ++i;
        int depth = 1;
        QString out;
        while (i < n && depth > 0) {
            const QChar ch = s[i++];
            if (ch == u'{') {
                ++depth;
                out += ch;
            } else if (ch == u'}') {
                --depth;
                if (depth > 0)
                    out += ch;
            } else {
                out += ch;
            }
        }
        return out.toHtmlEscaped();
    }

    QString parseBracketOpt()
    {
        skipSpaces();
        if (i >= n || s[i] != u'[')
            return {};
        ++i;
        QString inner;
        int depth = 0;
        while (i < n) {
            if (s[i] == u']' && depth == 0) {
                ++i;
                break;
            }
            if (s[i] == u'{')
                ++depth;
            else if (s[i] == u'}' && depth > 0)
                --depth;
            inner += s[i++];
        }
        Parser sub(inner, false, opt);
        return sub.parseAll();
    }

    bool isBigOp(const QString &cmd) const
    {
        return cmd == QLatin1String("sum") || cmd == QLatin1String("prod") || cmd == QLatin1String("int") ||
               cmd == QLatin1String("iint") || cmd == QLatin1String("iiint") || cmd == QLatin1String("oint") ||
               cmd == QLatin1String("bigcup") || cmd == QLatin1String("bigcap") || cmd == QLatin1String("lim");
    }

    QString parseSequence(bool stopAtBrace, bool upright = false)
    {
        QString out;
        while (i < n) {
            const QChar ch = s[i];
            if (stopAtBrace && ch == u'}') {
                ++i;
                break;
            }
            if (ch.isSpace()) {
                ++i;
                continue;
            }

            QString atom = parseAtom(upright);

            // Collect trailing subscripts/superscripts attached to this atom
            QString subHtml, supHtml, supRaw;
            while (true) {
                skipSpaces();
                if (i < n && s[i] == u'_') {
                    ++i;
                    ++scriptDepth;
                    subHtml = parseArg(upright);
                    --scriptDepth;
                } else if (i < n && s[i] == u'^') {
                    ++i;
                    const qsizetype rawStart = i;
                    ++scriptDepth;
                    supHtml = parseArg(upright);
                    --scriptDepth;
                    supRaw = s.mid(rawStart, i - rawStart).trimmed();
                    if (supRaw.startsWith(u'{') && supRaw.endsWith(u'}') && supRaw.size() >= 2)
                        supRaw = supRaw.mid(1, supRaw.size() - 2).trimmed();
                } else {
                    break;
                }
            }

            if (!subHtml.isEmpty() || !supHtml.isEmpty()) {
                out += atom;
                if (!subHtml.isEmpty())
                    out += QStringLiteral("<sub>") + subHtml + QStringLiteral("</sub>");
                if (!supHtml.isEmpty()) {
                    if (scriptDepth > 0) {
                        const QString uni = toUnicodeSup(supRaw);
                        out += uni.isEmpty() ? (QStringLiteral("<sup>") + supHtml + QStringLiteral("</sup>")) : uni;
                    } else {
                        out += QStringLiteral("<sup>") + supHtml + QStringLiteral("</sup>");
                    }
                }
            } else {
                out += atom;
            }
        }
        return out;
    }

    QString parseAtom(bool upright)
    {
        if (i >= n)
            return {};
        const QChar ch = s[i];

        if (ch == u'{') {
            ++i;
            return parseSequence(true, upright);
        }

        if (ch == u'\\')
            return parseCommand(upright);

        ++i;

        // ASCII minus as true mathematical minus sign
        if (ch == u'-')
            return QStringLiteral("&thinsp;&minus;&thinsp;");
        if (ch == u'+' || ch == u'=' || ch == u'<' || ch == u'>')
            return QStringLiteral("&thinsp;") + QString(ch).toHtmlEscaped() + QStringLiteral("&thinsp;");
        if (ch == u',')
            return QStringLiteral(",&thinsp;");
        if (ch == u'\'')
            return QStringLiteral("\u2032");
        if (ch == u'~')
            return QStringLiteral("&nbsp;");

        if (!upright && ch.isLetter())
            return QStringLiteral("<i>") + QString(ch).toHtmlEscaped() + QStringLiteral("</i>");

        return QString(ch).toHtmlEscaped();
    }

    QString parseCommand(bool upright)
    {
        ++i; // skip '\'
        if (i >= n)
            return QStringLiteral("\\");

        // Single non-letter control symbols: \, \; \: \! \{ \} \| \\ \% \_
        if (!s[i].isLetter()) {
            const QChar c = s[i++];
            switch (c.unicode()) {
            case ',': return QStringLiteral("&thinsp;");
            case ';': return QStringLiteral("&ensp;");
            case ':': return QStringLiteral("&thinsp;");
            case '!': return {};
            case ' ': return QStringLiteral("&nbsp;");
            case '\\': return QStringLiteral("<br>");
            case '|': return QStringLiteral("\u2016");
            case '{': case '}': case '%': case '_': case '&': case '#': case '$':
                return QString(c).toHtmlEscaped();
            default:
                return QString(c).toHtmlEscaped();
            }
        }

        const qsizetype start = i;
        while (i < n && s[i].isLetter())
            ++i;
        const QString cmd = s.mid(start, i - start);

        if (cmd == QLatin1String("quad"))
            return QStringLiteral("&emsp;");
        if (cmd == QLatin1String("qquad"))
            return QStringLiteral("&emsp;&emsp;");
        if (cmd == QLatin1String("left") || cmd == QLatin1String("right") ||
            cmd == QLatin1String("big") || cmd == QLatin1String("Big") ||
            cmd == QLatin1String("bigg") || cmd == QLatin1String("Bigg")) {
            skipSpaces();
            if (i < n && s[i] == u'.') {
                ++i;
                return {};
            }
            return {};
        }

        if (cmd == QLatin1String("frac") || cmd == QLatin1String("dfrac") || cmd == QLatin1String("tfrac")) {
            const bool inlineFrac = !display && cmd != QLatin1String("dfrac");
            if (inlineFrac)
                ++scriptDepth;
            const QString num = parseArg(upright);
            const QString den = parseArg(upright);
            if (inlineFrac)
                --scriptDepth;
            if (!inlineFrac) {
                return QStringLiteral(
                           "<table cellspacing=\"0\" cellpadding=\"0\" "
                           "style=\"display:inline-table; vertical-align:middle; margin:0px 2px;\">"
                           "<tr><td align=\"center\" style=\"padding:0px 4px 1px 4px; font-size:%1pt;\">%2</td></tr>"
                           "<tr><td height=\"1\" bgcolor=\"%3\" style=\"font-size:1px;\"></td></tr>"
                           "<tr><td align=\"center\" style=\"padding:1px 4px 0px 4px; font-size:%1pt;\">%4</td></tr>"
                           "</table>")
                    .arg(opt.basePt * 0.92, 0, 'f', 1)
                    .arg(num, opt.pal.fg, den);
            }
            return QStringLiteral("<sup>") + num + QStringLiteral("</sup>\u2044<sub>") + den + QStringLiteral("</sub>");
        }

        if (cmd == QLatin1String("sqrt")) {
            const QString nth = parseBracketOpt();
            const QString rad = parseArg(upright);
            QString prefix = nth.isEmpty() ? QString() : (QStringLiteral("<sup>") + nth + QStringLiteral("</sup>"));
            return prefix + QStringLiteral("\u221A<span style=\"text-decoration:overline;\">&thinsp;") + rad +
                   QStringLiteral("&thinsp;</span>");
        }

        if (cmd == QLatin1String("mathbf") || cmd == QLatin1String("boldsymbol") || cmd == QLatin1String("bm")) {
            return QStringLiteral("<b>") + parseArg(true) + QStringLiteral("</b>");
        }
        if (cmd == QLatin1String("mathrm") || cmd == QLatin1String("operatorname")) {
            return QStringLiteral("<span style=\"font-style:normal;\">") + parseArg(true) + QStringLiteral("</span>");
        }
        if (cmd == QLatin1String("text") || cmd == QLatin1String("textrm") || cmd == QLatin1String("mbox")) {
            return QStringLiteral("<span style=\"font-family:'") + opt.bodyFamily +
                   QStringLiteral("'; font-style:normal;\">") + parseRawGroup() + QStringLiteral("</span>");
        }
        if (cmd == QLatin1String("mathit") || cmd == QLatin1String("textit")) {
            return QStringLiteral("<i>") + parseArg(false) + QStringLiteral("</i>");
        }
        if (cmd == QLatin1String("mathbb")) {
            const QString raw = parseRawGroup();
            QString res;
            for (const QChar c : raw)
                res += blackboardChar(c);
            return res;
        }
        if (cmd == QLatin1String("overline") || cmd == QLatin1String("bar")) {
            return QStringLiteral("<span style=\"text-decoration:overline;\">") + parseArg(upright) +
                   QStringLiteral("</span>");
        }
        if (cmd == QLatin1String("underline")) {
            return QStringLiteral("<u>") + parseArg(upright) + QStringLiteral("</u>");
        }
        if (cmd == QLatin1String("hat")) {
            return parseArg(upright) + QStringLiteral("\u0302");
        }
        if (cmd == QLatin1String("vec")) {
            return parseArg(upright) + QStringLiteral("\u20D7");
        }
        if (cmd == QLatin1String("dot")) {
            return parseArg(upright) + QStringLiteral("\u0307");
        }
        if (cmd == QLatin1String("ddot")) {
            return parseArg(upright) + QStringLiteral("\u0308");
        }
        if (cmd == QLatin1String("tilde")) {
            return parseArg(upright) + QStringLiteral("\u0303");
        }

        if (isBigOp(cmd)) {
            const QString sym = symbolMap().value(cmd, cmd);
            const double scale = display ? 1.55 : 1.2;
            return QStringLiteral("<span style=\"font-style:normal; font-size:%1pt;\">%2</span>")
                .arg(opt.basePt * scale, 0, 'f', 1)
                .arg(sym);
        }

        if (const auto it = uprightFunctions().constFind(cmd); it != uprightFunctions().constEnd()) {
            return QStringLiteral("<span style=\"font-style:normal;\">") + *it + QStringLiteral("</span>&thinsp;");
        }

        if (const auto it = symbolMap().constFind(cmd); it != symbolMap().constEnd()) {
            return *it;
        }

        // Unknown command: render cleanly without raw backslash clutter if simple
        return QStringLiteral("\\") + cmd.toHtmlEscaped();
    }
};

} // namespace

QString MathRenderer::toHtml(const QString &latex, bool display, const RenderOptions &opt)
{
    Parser p(latex.trimmed(), display, opt);
    const QString body = p.parseAll();

    if (display) {
        return QStringLiteral(
                   "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" bgcolor=\"%1\" "
                   "style=\"margin-top:6px; margin-bottom:14px; border-style:none;\">"
                   "<tr><td align=\"center\" style=\"padding:10px 14px; color:%2; %3\">%4</td></tr></table>")
            .arg(opt.pal.codeBg, opt.pal.fg, mathFontCss(opt, 1.15), body);
    }

    return QStringLiteral("<span style=\"color:%1; %2\">%3</span>")
        .arg(opt.pal.fg, mathFontCss(opt, 1.04), body);
}
