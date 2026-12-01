#include "MathRenderer.h"

#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QSet>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace {

// Select a true serif font (with real italic & bold faces) for variables/text,
// and an OpenType TeX math font specifically for tall operators (∫, ∑, ∏).
QString serifMathFamily()
{
    static const QString family = []() {
        const QStringList preferred = {
            QStringLiteral("STIX Two Text"),
            QStringLiteral("Noto Serif"),
            QStringLiteral("Liberation Serif"),
            QStringLiteral("DejaVu Serif"),
            QStringLiteral("Georgia"),
        };
        const QStringList available = QFontDatabase::families();
        for (const QString &name : preferred) {
            if (available.contains(name, Qt::CaseInsensitive))
                return name;
        }
        return QStringLiteral("serif");
    }();
    return family;
}

QString bigOpMathFamily()
{
    static const QString family = []() {
        const QStringList preferred = {
            QStringLiteral("DejaVu Math TeX Gyre"),
            QStringLiteral("STIX Two Math"),
            QStringLiteral("Latin Modern Math"),
            QStringLiteral("Cambria Math"),
            QStringLiteral("Noto Sans Math"),
        };
        const QStringList available = QFontDatabase::families();
        for (const QString &name : preferred) {
            if (available.contains(name, Qt::CaseInsensitive))
                return name;
        }
        return serifMathFamily();
    }();
    return family;
}

QFont makeMathFont(double ptSize, bool italic = false, bool bold = false, const QString &overrideFamily = QString())
{
    QFont f(overrideFamily.isEmpty() ? serifMathFamily() : overrideFamily);
    f.setPointSizeF(qMax(5.8, ptSize));
    f.setItalic(italic);
    f.setBold(bold);
    f.setHintingPreference(QFont::PreferVerticalHinting);
    f.setStyleStrategy(QFont::PreferAntialias);
    return f;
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
        // Binary / relational / miscellaneous symbols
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
        {QStringLiteral("mid"), QStringLiteral("|")},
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

bool isBinaryOrRelCmd(const QString &cmd)
{
    static const QSet<QString> s = {
        QStringLiteral("pm"), QStringLiteral("mp"), QStringLiteral("times"), QStringLiteral("cdot"),
        QStringLiteral("div"), QStringLiteral("ast"), QStringLiteral("star"), QStringLiteral("circ"),
        QStringLiteral("oplus"), QStringLiteral("otimes"), QStringLiteral("le"), QStringLiteral("leq"),
        QStringLiteral("ge"), QStringLiteral("geq"), QStringLiteral("ne"), QStringLiteral("neq"),
        QStringLiteral("approx"), QStringLiteral("equiv"), QStringLiteral("sim"), QStringLiteral("simeq"),
        QStringLiteral("cong"), QStringLiteral("propto"), QStringLiteral("ll"), QStringLiteral("gg"),
        QStringLiteral("land"), QStringLiteral("lor"), QStringLiteral("in"), QStringLiteral("notin"),
        QStringLiteral("ni"), QStringLiteral("subset"), QStringLiteral("subseteq"), QStringLiteral("supset"),
        QStringLiteral("supseteq"), QStringLiteral("cup"), QStringLiteral("cap"), QStringLiteral("to"),
        QStringLiteral("rightarrow"), QStringLiteral("leftarrow"), QStringLiteral("leftrightarrow"),
        QStringLiteral("Rightarrow"), QStringLiteral("Leftarrow"), QStringLiteral("Leftrightarrow"),
        QStringLiteral("implies"), QStringLiteral("iff"), QStringLiteral("mapsto"), QStringLiteral("mid"),
    };
    return s.contains(cmd);
}

bool isUprightFunction(const QString &cmd)
{
    static const QSet<QString> s = {
        QStringLiteral("sin"), QStringLiteral("cos"), QStringLiteral("tan"), QStringLiteral("cot"),
        QStringLiteral("sec"), QStringLiteral("csc"), QStringLiteral("arcsin"), QStringLiteral("arccos"),
        QStringLiteral("arctan"), QStringLiteral("sinh"), QStringLiteral("cosh"), QStringLiteral("tanh"),
        QStringLiteral("log"), QStringLiteral("ln"), QStringLiteral("exp"), QStringLiteral("det"),
        QStringLiteral("lim"), QStringLiteral("max"), QStringLiteral("min"), QStringLiteral("sup"),
        QStringLiteral("inf"), QStringLiteral("arg"), QStringLiteral("deg"), QStringLiteral("gcd"),
        QStringLiteral("mod"), QStringLiteral("bmod"), QStringLiteral("pmod"), QStringLiteral("ker"),
        QStringLiteral("dim"), QStringLiteral("rank"), QStringLiteral("tr"), QStringLiteral("Pr"),
    };
    return s.contains(cmd);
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
    default:  return QString(c);
    }
}

// ============================================================ TeX Layout Boxes
enum class OpKind { Normal, BigStacked, BigIntegral };

struct Box {
    qreal width = 0;
    qreal ascent = 0;   // height above baseline
    qreal descent = 0;  // depth below baseline (positive downwards)
    qreal italicCorr = 0;
    OpKind opKind = OpKind::Normal;

    virtual ~Box() = default;
    // Draw with baseline at y, left edge at x.
    virtual void draw(QPainter &p, qreal x, qreal y) const = 0;
};

using BoxPtr = std::unique_ptr<Box>;

struct SpaceBox final : Box {
    explicit SpaceBox(qreal w) { width = w; }
    void draw(QPainter &, qreal, qreal) const override {}
};

struct GlyphBox final : Box {
    QString text;
    QFont font;
    qreal yOffset = 0;
    qreal leftPad = 0;

    GlyphBox(const QString &t, const QFont &f, OpKind kind = OpKind::Normal, qreal vShift = 0)
        : text(t), font(f), yOffset(vShift)
    {
        opKind = kind;
        const QFontMetricsF fm(font);
        const QRectF tight = fm.tightBoundingRect(text);
        const qreal adv = fm.horizontalAdvance(text);
        leftPad = tight.left() < -0.5 ? -tight.left() * 0.5 : 0.0;
        width = leftPad + adv;
        ascent = qMax(0.0, -tight.top() - yOffset);
        descent = qMax(0.0, tight.bottom() + yOffset);
        if (ascent < 0.5 && descent < 0.5)
            ascent = fm.xHeight();
        if (font.italic())
            italicCorr = qMax(0.0, tight.right() - adv);
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        p.setFont(font);
        p.drawText(QPointF(x + leftPad, y + yOffset), text);
    }
};

struct RowBox final : Box {
    std::vector<BoxPtr> items;

    void add(BoxPtr b)
    {
        if (!b)
            return;
        width += b->width;
        ascent = qMax(ascent, b->ascent);
        descent = qMax(descent, b->descent);
        items.push_back(std::move(b));
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        qreal cx = x;
        for (const auto &b : items) {
            b->draw(p, cx, y);
            cx += b->width;
        }
    }
};

struct ScriptBox final : Box {
    BoxPtr base;
    BoxPtr sub;
    BoxPtr sup;
    qreal baseX = 0;
    qreal subX = 0, subY = 0;
    qreal supX = 0, supY = 0;

    ScriptBox(BoxPtr b, BoxPtr sb, BoxPtr sp, qreal fontSize)
        : base(std::move(b)), sub(std::move(sb)), sup(std::move(sp))
    {
        if (!base)
            return;

        if (base->opKind == OpKind::BigStacked) {
            // Center upper limit directly above operator, lower limit directly below
            const qreal gap = qMax(1.8, fontSize * 0.14);
            const qreal totalW = qMax(base->width, qMax(sub ? sub->width : 0.0, sup ? sup->width : 0.0));
            baseX = (totalW - base->width) * 0.5;
            ascent = base->ascent;
            descent = base->descent;
            if (sup) {
                supX = (totalW - sup->width) * 0.5;
                // sup baseline is placed so sup's bottom sits `gap` above base's top
                supY = -(base->ascent + gap + sup->descent);
                ascent = qMax(ascent, -supY + sup->ascent);
            }
            if (sub) {
                subX = (totalW - sub->width) * 0.5;
                // sub baseline is placed so sub's top sits `gap` below base's bottom
                subY = base->descent + gap + sub->ascent;
                descent = qMax(descent, subY + sub->descent);
            }
            width = totalW + fontSize * 0.14;
            return;
        }

        if (base->opKind == OpKind::BigIntegral) {
            // Classic TeX integral limits: upper tucked top-right, lower tucked bottom-right
            baseX = 0;
            ascent = base->ascent;
            descent = base->descent;
            qreal maxRight = base->width;
            const qreal supShiftX = base->width + fontSize * 0.12;
            const qreal subShiftX = qMax(base->width * 0.72, base->width - fontSize * 0.10);
            if (sup) {
                supX = supShiftX;
                supY = -(base->ascent - sup->ascent * 0.35);
                ascent = qMax(ascent, -supY + sup->ascent);
                maxRight = qMax(maxRight, supX + sup->width);
            }
            if (sub) {
                subX = subShiftX;
                subY = base->descent + sub->ascent * 0.45;
                descent = qMax(descent, subY + sub->descent);
                maxRight = qMax(maxRight, subX + sub->width);
            }
            width = maxRight + fontSize * 0.12;
            return;
        }

        // Standard base with stacked sub/sup at the same X coordinate
        baseX = 0;
        const qreal xSub = base->width + fontSize * 0.02;
        const qreal xSup = base->width + base->italicCorr * 0.65 + fontSize * 0.04;
        ascent = base->ascent;
        descent = base->descent;
        qreal maxRight = base->width;

        if (sup) {
            supX = xSup;
            // Anchor superscript near top of base (at least 0.42*fontSize above baseline)
            const qreal targetBottom = qMax(fontSize * 0.40, base->ascent - fontSize * 0.28);
            supY = -(targetBottom + sup->descent);
            ascent = qMax(ascent, -supY + sup->ascent);
            maxRight = qMax(maxRight, supX + sup->width);
        }
        if (sub) {
            subX = xSub;
            const qreal targetTop = qMax(fontSize * 0.14, base->descent + fontSize * 0.08);
            subY = targetTop + sub->ascent * 0.65;
            // Ensure vertical separation when both sub and sup exist
            if (sup) {
                const qreal supBottom = supY + sup->descent;
                const qreal subTop = subY - sub->ascent;
                const qreal minGap = qMax(1.5, fontSize * 0.12);
                if (subTop - supBottom < minGap) {
                    const qreal push = (minGap - (subTop - supBottom)) * 0.5;
                    supY -= push;
                    subY += push;
                    ascent = qMax(ascent, -supY + sup->ascent);
                }
            }
            descent = qMax(descent, subY + sub->descent);
            maxRight = qMax(maxRight, subX + sub->width);
        }
        width = maxRight + fontSize * 0.04;
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        if (base)
            base->draw(p, x + baseX, y);
        if (sup)
            sup->draw(p, x + supX, y + supY);
        if (sub)
            sub->draw(p, x + subX, y + subY);
    }
};

struct FracBox final : Box {
    BoxPtr num;
    BoxPtr den;
    qreal axis = 0;
    qreal ruleH = 1.1;
    qreal padX = 3.0;
    qreal numY = 0;
    qreal denY = 0;

    FracBox(BoxPtr n, BoxPtr d, qreal fontSize)
        : num(std::move(n)), den(std::move(d))
    {
        axis = fontSize * 0.34;
        ruleH = qMax(0.9, fontSize * 0.068);
        padX = qMax(2.5, fontSize * 0.20);
        const qreal gap = qMax(2.2, fontSize * 0.18);
        const qreal innerW = qMax(num ? num->width : 0.0, den ? den->width : 0.0);
        width = innerW + padX * 2.0 + 2.0;

        const qreal numAsc = num ? num->ascent : 0.0;
        const qreal numDes = num ? num->descent : 0.0;
        const qreal denAsc = den ? den->ascent : 0.0;
        const qreal denDes = den ? den->descent : 0.0;

        numY = -(axis + ruleH * 0.5 + gap + numDes);
        denY = -(axis - ruleH * 0.5 - gap - denAsc);
        ascent = -numY + numAsc;
        descent = qMax(0.0, denY + denDes);
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        const qreal barX = x + 1.0;
        const qreal barW = width - 2.0;
        if (num)
            num->draw(p, barX + (barW - num->width) * 0.5, y + numY);
        if (den)
            den->draw(p, barX + (barW - den->width) * 0.5, y + denY);

        p.save();
        p.fillRect(QRectF(barX, y - axis - ruleH * 0.5, barW, ruleH), p.pen().color());
        p.restore();
    }
};

struct SqrtBox final : Box {
    BoxPtr index;
    BoxPtr body;
    qreal ruleH = 1.1;
    qreal hookW = 8.0;
    qreal topGap = 2.5;
    qreal bodyX = 0;
    qreal idxX = 0, idxY = 0;

    SqrtBox(BoxPtr idx, BoxPtr b, qreal fontSize)
        : index(std::move(idx)), body(std::move(b))
    {
        ruleH = qMax(0.95, fontSize * 0.072);
        topGap = qMax(2.8, fontSize * 0.23);
        const qreal bodyAsc = body ? body->ascent : fontSize * 0.7;
        const qreal bodyDes = body ? body->descent : 0.0;
        const qreal totalH = bodyAsc + bodyDes + topGap;
        hookW = qMax(fontSize * 0.65, totalH * 0.42);

        qreal leftExtra = 0.0;
        if (index) {
            leftExtra = qMax(0.0, index->width - hookW * 0.42);
            idxX = leftExtra + hookW * 0.42 - index->width;
            idxY = -(bodyAsc * 0.48 + index->descent);
        }

        bodyX = leftExtra + hookW + fontSize * 0.12;
        const qreal rightPad = fontSize * 0.14;
        width = bodyX + (body ? body->width : 0.0) + rightPad;
        ascent = bodyAsc + topGap + ruleH;
        if (index)
            ascent = qMax(ascent, -idxY + index->ascent);
        descent = bodyDes + 1.0;
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        const qreal topY = y - (body ? body->ascent : 8.0) - topGap;
        const qreal botY = y + (body ? body->descent : 0.0) + 0.5;
        const qreal leftX = x + bodyX - hookW - 1.0;
        const qreal midY = topY + (botY - topY) * 0.56;

        QPainterPath path;
        path.moveTo(leftX, midY + 1.5);
        path.lineTo(leftX + hookW * 0.24, midY);
        path.lineTo(leftX + hookW * 0.52, botY);
        path.lineTo(x + bodyX - 1.0, topY);
        path.lineTo(x + width - 1.0, topY);

        p.save();
        QPen pen(p.pen().color(), ruleH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        p.restore();

        if (index)
            index->draw(p, x + idxX, y + idxY);
        if (body)
            body->draw(p, x + bodyX, y);
    }
};

struct AccentBox final : Box {
    enum Kind { Overline, Underline, Hat, Vec, Tilde, Dot, Ddot };
    BoxPtr body;
    Kind kind;
    qreal fontSize;

    AccentBox(BoxPtr b, Kind k, qreal fs)
        : body(std::move(b)), kind(k), fontSize(fs)
    {
        width = body ? body->width : 0.0;
        ascent = body ? body->ascent : 0.0;
        descent = body ? body->descent : 0.0;
        if (kind == Underline)
            descent += qMax(2.5, fs * 0.22);
        else
            ascent += qMax(3.2, fs * 0.30);
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        if (body)
            body->draw(p, x, y);
        const qreal lw = qMax(0.9, fontSize * 0.07);
        const qreal topY = y - (body ? body->ascent : 0.0) - qMax(2.0, fontSize * 0.16);
        p.save();
        p.setPen(QPen(p.pen().color(), lw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        switch (kind) {
        case Overline:
            p.drawLine(QPointF(x, topY), QPointF(x + width, topY));
            break;
        case Underline: {
            const qreal by = y + (body ? body->descent : 0.0) + qMax(1.8, fontSize * 0.14);
            p.drawLine(QPointF(x, by), QPointF(x + width, by));
            break;
        }
        case Hat: {
            const qreal cx = x + width * 0.5;
            const qreal hw = qMin(width * 0.45, fontSize * 0.28);
            const qreal hh = fontSize * 0.18;
            p.drawLine(QPointF(cx - hw, topY), QPointF(cx, topY - hh));
            p.drawLine(QPointF(cx, topY - hh), QPointF(cx + hw, topY));
            break;
        }
        case Vec: {
            const qreal x0 = x + 1.0;
            const qreal x1 = x + width - 1.0;
            const qreal ah = fontSize * 0.16;
            p.drawLine(QPointF(x0, topY), QPointF(x1, topY));
            p.drawLine(QPointF(x1 - ah, topY - ah * 0.7), QPointF(x1, topY));
            p.drawLine(QPointF(x1 - ah, topY + ah * 0.7), QPointF(x1, topY));
            break;
        }
        case Tilde: {
            const qreal cx = x + width * 0.5;
            const qreal hw = qMin(width * 0.45, fontSize * 0.30);
            const qreal hh = fontSize * 0.14;
            QPainterPath tp;
            tp.moveTo(cx - hw, topY);
            tp.cubicTo(cx - hw * 0.4, topY - hh * 1.4, cx + hw * 0.4, topY + hh * 1.4, cx + hw, topY);
            p.drawPath(tp);
            break;
        }
        case Dot:
        case Ddot: {
            p.setBrush(p.pen().color());
            p.setPen(Qt::NoPen);
            const qreal r = qMax(1.0, fontSize * 0.08);
            const qreal cx = x + width * 0.5;
            if (kind == Dot) {
                p.drawEllipse(QPointF(cx, topY - r), r, r);
            } else {
                const qreal dx = r * 2.1;
                p.drawEllipse(QPointF(cx - dx, topY - r), r, r);
                p.drawEllipse(QPointF(cx + dx, topY - r), r, r);
            }
            break;
        }
        }
        p.restore();
    }
};

struct DelimBox final : Box {
    QString leftDelim;
    QString rightDelim;
    BoxPtr body;
    qreal fontSize;
    qreal leftW = 0;
    qreal rightW = 0;

    static qreal delimWidth(const QString &d, qreal totalH, qreal fs)
    {
        if (d.isEmpty() || d == QLatin1String("."))
            return 0.0;
        if (d == QLatin1String("|"))
            return qMax(4.0, fs * 0.32);
        if (d == QLatin1String("||") || d == QStringLiteral("\u2016"))
            return qMax(6.0, fs * 0.45);
        return qMax(fs * 0.38, qMin(totalH * 0.24, fs * 0.72));
    }

    static void drawDelim(QPainter &p, const QString &d, qreal x, qreal topY, qreal botY, qreal w, qreal fs)
    {
        if (d.isEmpty() || d == QLatin1String("."))
            return;
        const qreal lw = qMax(1.0, fs * 0.08);
        const qreal midY = (topY + botY) * 0.5;
        p.save();
        p.setPen(QPen(p.pen().color(), lw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);

        if (d == QLatin1String("(")) {
            QPainterPath path;
            path.moveTo(x + w * 0.82, topY);
            path.quadTo(x + w * 0.08, midY, x + w * 0.82, botY);
            p.drawPath(path);
        } else if (d == QLatin1String(")")) {
            QPainterPath path;
            path.moveTo(x + w * 0.18, topY);
            path.quadTo(x + w * 0.92, midY, x + w * 0.18, botY);
            p.drawPath(path);
        } else if (d == QLatin1String("[")) {
            p.drawLine(QPointF(x + w * 0.8, topY), QPointF(x + w * 0.25, topY));
            p.drawLine(QPointF(x + w * 0.25, topY), QPointF(x + w * 0.25, botY));
            p.drawLine(QPointF(x + w * 0.25, botY), QPointF(x + w * 0.8, botY));
        } else if (d == QLatin1String("]")) {
            p.drawLine(QPointF(x + w * 0.2, topY), QPointF(x + w * 0.75, topY));
            p.drawLine(QPointF(x + w * 0.75, topY), QPointF(x + w * 0.75, botY));
            p.drawLine(QPointF(x + w * 0.75, botY), QPointF(x + w * 0.2, botY));
        } else if (d == QLatin1String("{")) {
            const qreal cx = x + w * 0.55;
            QPainterPath path;
            path.moveTo(x + w * 0.85, topY);
            path.quadTo(cx, topY, cx, topY + (midY - topY) * 0.4);
            path.lineTo(cx, midY - (midY - topY) * 0.2);
            path.quadTo(cx, midY, x + w * 0.15, midY);
            path.quadTo(cx, midY, cx, midY + (botY - midY) * 0.2);
            path.lineTo(cx, botY - (botY - midY) * 0.4);
            path.quadTo(cx, botY, x + w * 0.85, botY);
            p.drawPath(path);
        } else if (d == QLatin1String("}")) {
            const qreal cx = x + w * 0.45;
            QPainterPath path;
            path.moveTo(x + w * 0.15, topY);
            path.quadTo(cx, topY, cx, topY + (midY - topY) * 0.4);
            path.lineTo(cx, midY - (midY - topY) * 0.2);
            path.quadTo(cx, midY, x + w * 0.85, midY);
            path.quadTo(cx, midY, cx, midY + (botY - midY) * 0.2);
            path.lineTo(cx, botY - (botY - midY) * 0.4);
            path.quadTo(cx, botY, x + w * 0.15, botY);
            p.drawPath(path);
        } else if (d == QLatin1String("|")) {
            p.drawLine(QPointF(x + w * 0.5, topY), QPointF(x + w * 0.5, botY));
        } else if (d == QLatin1String("||") || d == QStringLiteral("\u2016")) {
            p.drawLine(QPointF(x + w * 0.32, topY), QPointF(x + w * 0.32, botY));
            p.drawLine(QPointF(x + w * 0.68, topY), QPointF(x + w * 0.68, botY));
        } else {
            QFont f = makeMathFont(fs * 1.15);
            p.setFont(f);
            p.drawText(QRectF(x, topY, w, botY - topY), Qt::AlignCenter, d);
        }
        p.restore();
    }

    DelimBox(const QString &l, const QString &r, BoxPtr b, qreal fs)
        : leftDelim(l), rightDelim(r), body(std::move(b)), fontSize(fs)
    {
        const qreal bAsc = body ? body->ascent : fs * 0.7;
        const qreal bDes = body ? body->descent : fs * 0.2;
        const qreal totalH = bAsc + bDes + 2.0;
        leftW = delimWidth(leftDelim, totalH, fs);
        rightW = delimWidth(rightDelim, totalH, fs);
        width = leftW + (body ? body->width : 0.0) + rightW;
        ascent = bAsc + 1.5;
        descent = bDes + 1.5;
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        const qreal topY = y - ascent + 1.0;
        const qreal botY = y + descent - 1.0;
        drawDelim(p, leftDelim, x, topY, botY, leftW, fontSize);
        if (body)
            body->draw(p, x + leftW, y);
        drawDelim(p, rightDelim, x + width - rightW, topY, botY, rightW, fontSize);
    }
};

struct MatrixBox final : Box {
    std::vector<std::vector<BoxPtr>> rows;
    std::vector<qreal> colWidths;
    std::vector<qreal> rowAscents;
    std::vector<qreal> rowDescents;
    qreal colGap = 10.0;
    qreal rowGap = 5.0;
    qreal totalH = 0;
    qreal axis = 0;
    bool leftAlign = false;

    MatrixBox(std::vector<std::vector<BoxPtr>> r, qreal fs, bool left = false)
        : rows(std::move(r)), colGap(fs * 0.9), rowGap(fs * 0.4), axis(fs * 0.34), leftAlign(left)
    {
        size_t maxCols = 0;
        for (const auto &row : rows)
            maxCols = qMax(maxCols, row.size());
        colWidths.assign(maxCols, 0.0);
        rowAscents.assign(rows.size(), fs * 0.6);
        rowDescents.assign(rows.size(), fs * 0.2);

        for (size_t ri = 0; ri < rows.size(); ++ri) {
            for (size_t ci = 0; ci < rows[ri].size(); ++ci) {
                if (const auto &cell = rows[ri][ci]) {
                    colWidths[ci] = qMax(colWidths[ci], cell->width);
                    rowAscents[ri] = qMax(rowAscents[ri], cell->ascent);
                    rowDescents[ri] = qMax(rowDescents[ri], cell->descent);
                }
            }
        }

        for (size_t ci = 0; ci < colWidths.size(); ++ci) {
            width += colWidths[ci];
            if (ci + 1 < colWidths.size())
                width += colGap;
        }
        for (size_t ri = 0; ri < rows.size(); ++ri) {
            totalH += rowAscents[ri] + rowDescents[ri];
            if (ri + 1 < rows.size())
                totalH += rowGap;
        }
        width += 4.0;
        ascent = totalH * 0.5 + axis;
        descent = qMax(0.0, totalH * 0.5 - axis);
    }

    void draw(QPainter &p, qreal x, qreal y) const override
    {
        qreal cy = y - ascent;
        for (size_t ri = 0; ri < rows.size(); ++ri) {
            const qreal baseY = cy + rowAscents[ri];
            qreal cx = x + 2.0;
            for (size_t ci = 0; ci < rows[ri].size(); ++ci) {
                if (const auto &cell = rows[ri][ci]) {
                    const qreal dx = leftAlign ? 0.0 : (colWidths[ci] - cell->width) * 0.5;
                    cell->draw(p, cx + dx, baseY);
                }
                cx += colWidths[ci] + colGap;
            }
            cy += rowAscents[ri] + rowDescents[ri] + rowGap;
        }
    }
};

// ============================================================ LaTeX Parser
struct StyleCtx {
    double pt = 11.0;
    bool display = false;
    bool upright = false;
    bool bold = false;
    QString textFamily;

    StyleCtx scriptStyle() const
    {
        StyleCtx c = *this;
        c.display = false;
        c.pt = qMax(6.0, pt * 0.68);
        return c;
    }

    StyleCtx fracStyle() const
    {
        StyleCtx c = *this;
        c.display = false;
        c.pt = qMax(6.5, pt * (display ? 0.90 : 0.78));
        return c;
    }
};

class MathParser
{
public:
    MathParser(const QString &src, const StyleCtx &rootStyle)
        : s(src), n(src.size()), root(rootStyle)
    {
    }

    BoxPtr parse()
    {
        return parseSequence(root, QString());
    }

private:
    const QString &s;
    qsizetype n = 0;
    qsizetype i = 0;
    StyleCtx root;

    void skipSpaces()
    {
        while (i < n && s[i].isSpace())
            ++i;
    }

    QString readRawGroup()
    {
        skipSpaces();
        if (i >= n)
            return {};
        if (s[i] != u'{')
            return QString(s[i++]);
        ++i;
        int depth = 1;
        QString out;
        while (i < n && depth > 0) {
            const QChar c = s[i++];
            if (c == u'{') {
                ++depth;
                out += c;
            } else if (c == u'}') {
                --depth;
                if (depth > 0)
                    out += c;
            } else {
                out += c;
            }
        }
        return out;
    }

    BoxPtr parseBracketOpt(const StyleCtx &ctx)
    {
        skipSpaces();
        if (i >= n || s[i] != u'[')
            return nullptr;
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
        MathParser sub(inner, ctx);
        return sub.parse();
    }

    QString readDelimiterToken()
    {
        skipSpaces();
        if (i >= n)
            return {};
        if (s[i] == u'\\') {
            ++i;
            if (i >= n)
                return {};
            if (!s[i].isLetter()) {
                const QChar c = s[i++];
                if (c == u'|')
                    return QStringLiteral("||");
                return QString(c);
            }
            const qsizetype st = i;
            while (i < n && s[i].isLetter())
                ++i;
            const QString cmd = s.mid(st, i - st);
            return symbolMap().value(cmd, cmd);
        }
        return QString(s[i++]);
    }

    bool peekCommand(const QString &name) const
    {
        qsizetype p = i;
        while (p < n && s[p].isSpace())
            ++p;
        if (p >= n || s[p] != u'\\')
            return false;
        ++p;
        if (p + name.size() > n)
            return false;
        if (QStringView(s).mid(p, name.size()) != name)
            return false;
        const qsizetype after = p + name.size();
        return after >= n || !s[after].isLetter();
    }

    BoxPtr parseArg(const StyleCtx &ctx)
    {
        skipSpaces();
        if (i >= n)
            return std::make_unique<SpaceBox>(0);
        if (s[i] == u'{') {
            ++i;
            return parseSequence(ctx, QStringLiteral("}"));
        }
        bool dummyExpect = true;
        return parseAtom(ctx, dummyExpect);
    }

    BoxPtr parseSequence(const StyleCtx &ctx, const QString &stopToken)
    {
        auto row = std::make_unique<RowBox>();
        bool expectOperand = true;

        while (i < n) {
            skipSpaces();
            if (i >= n)
                break;

            if (stopToken == QLatin1String("}") && s[i] == u'}') {
                ++i;
                break;
            }
            if (stopToken == QLatin1String("\\right") && peekCommand(QStringLiteral("right"))) {
                break;
            }
            if (stopToken == QLatin1String("cell")) {
                if (s[i] == u'&')
                    break;
                if (i + 1 < n && s[i] == u'\\' && s[i + 1] == u'\\')
                    break;
                if (peekCommand(QStringLiteral("end")))
                    break;
            }

            const bool wasExpecting = expectOperand;
            BoxPtr atom = parseAtom(ctx, expectOperand);
            if (!atom)
                continue;

            // Attach trailing subscripts / superscripts to this atom
            BoxPtr sub, sup;
            while (true) {
                skipSpaces();
                if (i < n && s[i] == u'_') {
                    ++i;
                    sub = parseArg(ctx.scriptStyle());
                } else if (i < n && s[i] == u'^') {
                    ++i;
                    sup = parseArg(ctx.scriptStyle());
                } else if (peekCommand(QStringLiteral("limits")) || peekCommand(QStringLiteral("nolimits"))) {
                    // Consume optional \limits / \nolimits hint
                    ++i;
                    while (i < n && s[i].isLetter())
                        ++i;
                } else {
                    break;
                }
            }

            if (sub || sup) {
                const bool bigOp = (atom->opKind != OpKind::Normal);
                row->add(std::make_unique<ScriptBox>(std::move(atom), std::move(sub), std::move(sup), ctx.pt));
                if (bigOp)
                    expectOperand = true;
            } else {
                Q_UNUSED(wasExpecting);
                row->add(std::move(atom));
            }
        }
        return row;
    }

    BoxPtr makePaddedOperator(const QString &sym, const StyleCtx &ctx, qreal pad)
    {
        auto row = std::make_unique<RowBox>();
        if (pad > 0)
            row->add(std::make_unique<SpaceBox>(pad));
        row->add(std::make_unique<GlyphBox>(sym, makeMathFont(ctx.pt, false, ctx.bold)));
        if (pad > 0)
            row->add(std::make_unique<SpaceBox>(pad));
        return row;
    }

    BoxPtr parseEnvironment(const StyleCtx &ctx)
    {
        const QString env = readRawGroup().trimmed();
        std::vector<std::vector<BoxPtr>> rows;
        std::vector<BoxPtr> curRow;

        while (i < n) {
            skipSpaces();
            if (peekCommand(QStringLiteral("end"))) {
                // consume \end{env}
                ++i;
                while (i < n && s[i].isLetter())
                    ++i;
                readRawGroup();
                break;
            }
            curRow.push_back(parseSequence(ctx, QStringLiteral("cell")));
            skipSpaces();
            if (i < n && s[i] == u'&') {
                ++i;
            } else if (i + 1 < n && s[i] == u'\\' && s[i + 1] == u'\\') {
                i += 2;
                rows.push_back(std::move(curRow));
                curRow.clear();
            }
        }
        if (!curRow.empty())
            rows.push_back(std::move(curRow));

        const bool isCases = (env == QLatin1String("cases"));
        auto mat = std::make_unique<MatrixBox>(std::move(rows), ctx.pt, isCases);

        if (env == QLatin1String("pmatrix"))
            return std::make_unique<DelimBox>(QStringLiteral("("), QStringLiteral(")"), std::move(mat), ctx.pt);
        if (env == QLatin1String("bmatrix"))
            return std::make_unique<DelimBox>(QStringLiteral("["), QStringLiteral("]"), std::move(mat), ctx.pt);
        if (env == QLatin1String("Bmatrix"))
            return std::make_unique<DelimBox>(QStringLiteral("{"), QStringLiteral("}"), std::move(mat), ctx.pt);
        if (env == QLatin1String("vmatrix"))
            return std::make_unique<DelimBox>(QStringLiteral("|"), QStringLiteral("|"), std::move(mat), ctx.pt);
        if (env == QLatin1String("Vmatrix"))
            return std::make_unique<DelimBox>(QStringLiteral("||"), QStringLiteral("||"), std::move(mat), ctx.pt);
        if (isCases)
            return std::make_unique<DelimBox>(QStringLiteral("{"), QString(), std::move(mat), ctx.pt);
        return mat;
    }

    BoxPtr parseAtom(const StyleCtx &ctx, bool &expectOperand)
    {
        if (i >= n)
            return nullptr;
        const QChar ch = s[i];

        if (ch == u'{') {
            ++i;
            expectOperand = false;
            return parseSequence(ctx, QStringLiteral("}"));
        }

        if (ch == u'\\')
            return parseCommand(ctx, expectOperand);

        ++i;

        // Unary vs binary +/-
        if (ch == u'-' || ch == u'+') {
            const QString sym = (ch == u'-') ? QStringLiteral("\u2212") : QStringLiteral("+");
            const qreal pad = expectOperand ? 0.0 : ctx.pt * 0.24;
            expectOperand = true;
            return makePaddedOperator(sym, ctx, pad);
        }
        if (ch == u'=' || ch == u'<' || ch == u'>') {
            expectOperand = true;
            return makePaddedOperator(QString(ch), ctx, ctx.pt * 0.30);
        }
        if (ch == u',' || ch == u';') {
            auto row = std::make_unique<RowBox>();
            row->add(std::make_unique<GlyphBox>(QString(ch), makeMathFont(ctx.pt, false, ctx.bold)));
            row->add(std::make_unique<SpaceBox>(ctx.pt * 0.22));
            expectOperand = true;
            return row;
        }
        if (ch == u'(' || ch == u'[') {
            expectOperand = true;
            return std::make_unique<GlyphBox>(QString(ch), makeMathFont(ctx.pt, false, ctx.bold));
        }
        if (ch == u')' || ch == u']') {
            expectOperand = false;
            return std::make_unique<GlyphBox>(QString(ch), makeMathFont(ctx.pt, false, ctx.bold));
        }
        if (ch == u'\'') {
            expectOperand = false;
            return std::make_unique<GlyphBox>(QStringLiteral("\u2032"), makeMathFont(ctx.pt, false, ctx.bold));
        }
        if (ch == u'~') {
            return std::make_unique<SpaceBox>(ctx.pt * 0.35);
        }

        // Group consecutive digits for crisp kerning
        if (ch.isDigit()) {
            QString num(ch);
            while (i < n && s[i].isDigit())
                num += s[i++];
            expectOperand = false;
            return std::make_unique<GlyphBox>(num, makeMathFont(ctx.pt, false, ctx.bold));
        }

        const bool italic = !ctx.upright && ch.isLetter();
        expectOperand = false;
        return std::make_unique<GlyphBox>(QString(ch), makeMathFont(ctx.pt, italic, ctx.bold));
    }

    BoxPtr parseCommand(const StyleCtx &ctx, bool &expectOperand)
    {
        ++i; // skip '\'
        if (i >= n)
            return std::make_unique<GlyphBox>(QStringLiteral("\\"), makeMathFont(ctx.pt));

        // Control symbols (\, \; \: \! \{ \} \| \\ \% \_)
        if (!s[i].isLetter()) {
            const QChar c = s[i++];
            switch (c.unicode()) {
            case ',': return std::make_unique<SpaceBox>(ctx.pt * 0.18);
            case ':': return std::make_unique<SpaceBox>(ctx.pt * 0.24);
            case ';': return std::make_unique<SpaceBox>(ctx.pt * 0.32);
            case '!': return std::make_unique<SpaceBox>(0.0);
            case ' ': return std::make_unique<SpaceBox>(ctx.pt * 0.35);
            case '|':
                expectOperand = false;
                return std::make_unique<GlyphBox>(QStringLiteral("\u2016"), makeMathFont(ctx.pt, false, ctx.bold));
            case '{':
                expectOperand = true;
                return std::make_unique<GlyphBox>(QStringLiteral("{"), makeMathFont(ctx.pt, false, ctx.bold));
            case '}':
                expectOperand = false;
                return std::make_unique<GlyphBox>(QStringLiteral("}"), makeMathFont(ctx.pt, false, ctx.bold));
            case '\\':
                expectOperand = true;
                return std::make_unique<SpaceBox>(ctx.pt * 0.8);
            default:
                expectOperand = false;
                return std::make_unique<GlyphBox>(QString(c), makeMathFont(ctx.pt, false, ctx.bold));
            }
        }

        const qsizetype start = i;
        while (i < n && s[i].isLetter())
            ++i;
        const QString cmd = s.mid(start, i - start);

        if (cmd == QLatin1String("quad"))
            return std::make_unique<SpaceBox>(ctx.pt * 0.9);
        if (cmd == QLatin1String("qquad"))
            return std::make_unique<SpaceBox>(ctx.pt * 1.8);

        if (cmd == QLatin1String("begin")) {
            expectOperand = false;
            return parseEnvironment(ctx);
        }

        if (cmd == QLatin1String("left")) {
            const QString lDelim = readDelimiterToken();
            BoxPtr inner = parseSequence(ctx, QStringLiteral("\\right"));
            QString rDelim;
            if (peekCommand(QStringLiteral("right"))) {
                skipSpaces();
                ++i;
                while (i < n && s[i].isLetter())
                    ++i;
                rDelim = readDelimiterToken();
            }
            expectOperand = false;
            return std::make_unique<DelimBox>(lDelim, rDelim, std::move(inner), ctx.pt);
        }
        if (cmd == QLatin1String("big") || cmd == QLatin1String("Big") ||
            cmd == QLatin1String("bigg") || cmd == QLatin1String("Bigg")) {
            return nullptr;
        }

        if (cmd == QLatin1String("frac") || cmd == QLatin1String("dfrac") || cmd == QLatin1String("tfrac")) {
            StyleCtx fc = ctx.fracStyle();
            if (cmd == QLatin1String("dfrac"))
                fc.pt = qMax(7.0, ctx.pt * 0.95);
            else if (cmd == QLatin1String("tfrac"))
                fc.pt = qMax(6.5, ctx.pt * 0.72);
            BoxPtr num = parseArg(fc);
            BoxPtr den = parseArg(fc);
            expectOperand = false;
            return std::make_unique<FracBox>(std::move(num), std::move(den), ctx.pt);
        }

        if (cmd == QLatin1String("sqrt")) {
            BoxPtr nth = parseBracketOpt(ctx.scriptStyle());
            BoxPtr body = parseArg(ctx);
            expectOperand = false;
            return std::make_unique<SqrtBox>(std::move(nth), std::move(body), ctx.pt);
        }

        if (cmd == QLatin1String("mathbf") || cmd == QLatin1String("boldsymbol") || cmd == QLatin1String("bm")) {
            StyleCtx bc = ctx;
            bc.bold = true;
            bc.upright = (cmd == QLatin1String("mathbf"));
            expectOperand = false;
            return parseArg(bc);
        }
        if (cmd == QLatin1String("mathrm") || cmd == QLatin1String("operatorname")) {
            StyleCtx uc = ctx;
            uc.upright = true;
            expectOperand = false;
            return parseArg(uc);
        }
        if (cmd == QLatin1String("mathit") || cmd == QLatin1String("textit")) {
            StyleCtx ic = ctx;
            ic.upright = false;
            expectOperand = false;
            return parseArg(ic);
        }
        if (cmd == QLatin1String("text") || cmd == QLatin1String("textrm") || cmd == QLatin1String("mbox")) {
            const QString txt = readRawGroup();
            expectOperand = false;
            return std::make_unique<GlyphBox>(txt, makeMathFont(ctx.pt, false, ctx.bold, ctx.textFamily));
        }
        if (cmd == QLatin1String("mathbb")) {
            const QString raw = readRawGroup();
            QString res;
            for (const QChar c : raw)
                res += blackboardChar(c);
            expectOperand = false;
            return std::make_unique<GlyphBox>(res, makeMathFont(ctx.pt, false, ctx.bold));
        }

        if (cmd == QLatin1String("overline") || cmd == QLatin1String("bar")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Overline, ctx.pt);
        }
        if (cmd == QLatin1String("underline")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Underline, ctx.pt);
        }
        if (cmd == QLatin1String("hat")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Hat, ctx.pt);
        }
        if (cmd == QLatin1String("vec")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Vec, ctx.pt);
        }
        if (cmd == QLatin1String("tilde")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Tilde, ctx.pt);
        }
        if (cmd == QLatin1String("dot")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Dot, ctx.pt);
        }
        if (cmd == QLatin1String("ddot")) {
            expectOperand = false;
            return std::make_unique<AccentBox>(parseArg(ctx), AccentBox::Ddot, ctx.pt);
        }

        // Big integral operators
        if (cmd == QLatin1String("int") || cmd == QLatin1String("iint") ||
            cmd == QLatin1String("iiint") || cmd == QLatin1String("oint")) {
            const QString sym = symbolMap().value(cmd);
            const double scale = ctx.display ? 1.85 : 1.45;
            const QFont f = makeMathFont(ctx.pt * scale, false, false, bigOpMathFamily());
            // Center the tall integral vertically on the math axis
            const QFontMetricsF fm(f);
            const QRectF tight = fm.tightBoundingRect(sym);
            const qreal glyphMid = (tight.top() + tight.bottom()) * 0.5;
            const qreal mathAxis = -ctx.pt * 0.34;
            expectOperand = true;
            return std::make_unique<GlyphBox>(sym, f, OpKind::BigIntegral, mathAxis - glyphMid);
        }

        // Big stacked operators (sum, prod, bigcup, bigcap)
        if (cmd == QLatin1String("sum") || cmd == QLatin1String("prod") ||
            cmd == QLatin1String("coprod") || cmd == QLatin1String("bigcup") || cmd == QLatin1String("bigcap")) {
            const QString sym = symbolMap().value(cmd);
            const double scale = ctx.display ? 1.65 : 1.35;
            const QFont f = makeMathFont(ctx.pt * scale, false, false, bigOpMathFamily());
            const QFontMetricsF fm(f);
            const QRectF tight = fm.tightBoundingRect(sym);
            const qreal glyphMid = (tight.top() + tight.bottom()) * 0.5;
            const qreal mathAxis = -ctx.pt * 0.34;
            expectOperand = true;
            return std::make_unique<GlyphBox>(sym, f, OpKind::BigStacked, mathAxis - glyphMid);
        }

        // lim with stacked subscript below
        if (cmd == QLatin1String("lim")) {
            expectOperand = true;
            return std::make_unique<GlyphBox>(QStringLiteral("lim"), makeMathFont(ctx.pt, false, ctx.bold),
                                              OpKind::BigStacked);
        }

        // Upright named functions (sin, cos, det, log, ...)
        if (isUprightFunction(cmd)) {
            auto row = std::make_unique<RowBox>();
            row->add(std::make_unique<GlyphBox>(cmd, makeMathFont(ctx.pt, false, ctx.bold)));
            row->add(std::make_unique<SpaceBox>(ctx.pt * 0.18));
            expectOperand = true;
            return row;
        }

        // Known math symbols
        if (const auto it = symbolMap().constFind(cmd); it != symbolMap().constEnd()) {
            const bool isBin = isBinaryOrRelCmd(cmd);
            if (isBin) {
                const qreal pad = expectOperand ? 0.0 : ctx.pt * 0.26;
                expectOperand = true;
                return makePaddedOperator(*it, ctx, pad);
            }
            expectOperand = false;
            return std::make_unique<GlyphBox>(*it, makeMathFont(ctx.pt, false, ctx.bold));
        }

        // Unknown command: show upright without crashing
        expectOperand = false;
        return std::make_unique<GlyphBox>(QStringLiteral("\\") + cmd, makeMathFont(ctx.pt, false, ctx.bold));
    }
};

} // namespace

MathRenderer::MathRenderOutput MathRenderer::renderImage(const QString &latex, bool display, const RenderOptions &opt)
{
    const QString trimmed = latex.trimmed();
    if (trimmed.isEmpty())
        return {};

    StyleCtx root;
    root.pt = opt.basePt * (display ? 1.28 : 1.12);
    root.display = display;
    root.textFamily = opt.bodyFamily;

    MathParser parser(trimmed, root);
    BoxPtr box = parser.parse();
    if (!box || box->width <= 0.1)
        return {};

    // Match the exact screen DPR so Qt's QTextDocumentLayout draws the image 1:1
    // without nearest-neighbor downscaling (which causes jagged edges on 1x displays).
    const qreal dpr = qMax<qreal>(1.0, opt.dpr);
    const qreal padX = display ? 6.0 : 2.0;
    const qreal padY = display ? 4.0 : 1.5;

    qreal topExtent = box->ascent + padY;
    qreal botExtent = box->descent + padY;

    // For inline math, align the math axis (0.34 * pt above baseline) to the
    // exact vertical midpoint of the image so `<img style="vertical-align:middle">`
    // lines up dead-level with the surrounding paragraph text.
    if (!display) {
        const qreal mathAxis = root.pt * 0.34;
        const qreal aboveAxis = qMax(0.0, topExtent - mathAxis);
        const qreal belowAxis = botExtent + mathAxis;
        const qreal half = qMax(aboveAxis, belowAxis);
        topExtent = half + mathAxis;
        botExtent = qMax(0.0, half - mathAxis);
    }

    const int logicalW = qMax(4, int(std::ceil(box->width + padX * 2.0)));
    const int logicalH = qMax(4, int(std::ceil(topExtent + botExtent)));

    QImage img(qRound(logicalW * dpr), qRound(logicalH * dpr), QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);

    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);
    painter.setPen(QColor(opt.pal.fg));
    box->draw(painter, padX, topExtent);
    painter.end();

    return {img, true};
}
