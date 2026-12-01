#include "MarkdownRenderer.h"

#include "CodeHighlighter.h"
#include "MathRenderer.h"

#include <md4c.h>

#include <QHash>
#include <QRegularExpression>
#include <QStringList>

MdPalette MdPalette::lightPalette()
{
    MdPalette p;
    p.dark = false;
    p.bg = QStringLiteral("#ffffff");
    p.fg = QStringLiteral("#1f2328");
    p.muted = QStringLiteral("#59636e");
    p.border = QStringLiteral("#d1d9e0");
    p.codeBg = QStringLiteral("#f6f8fa");
    p.inlineCodeBg = QStringLiteral("#eff1f3");
    p.link = QStringLiteral("#0969da");
    p.headBg = QStringLiteral("#f6f8fa");
    p.stripeBg = QStringLiteral("#f6f8fa");
    p.markBg = QStringLiteral("#fff8c5");
    p.rule = QStringLiteral("#d1d9e0");
    p.note = QStringLiteral("#0969da");
    p.tip = QStringLiteral("#1a7f37");
    p.important = QStringLiteral("#8250df");
    p.warning = QStringLiteral("#9a6700");
    p.caution = QStringLiteral("#d1242f");
    return p;
}

MdPalette MdPalette::darkPalette()
{
    MdPalette p;
    p.dark = true;
    p.bg = QStringLiteral("#0d1117");
    p.fg = QStringLiteral("#e6edf3");
    p.muted = QStringLiteral("#9198a1");
    p.border = QStringLiteral("#3d444d");
    p.codeBg = QStringLiteral("#151b23");
    p.inlineCodeBg = QStringLiteral("#262c36");
    p.link = QStringLiteral("#4493f8");
    p.headBg = QStringLiteral("#151b23");
    p.stripeBg = QStringLiteral("#151b23");
    p.markBg = QStringLiteral("#5c4a12");
    p.rule = QStringLiteral("#3d444d");
    p.note = QStringLiteral("#4493f8");
    p.tip = QStringLiteral("#3fb950");
    p.important = QStringLiteral("#ab7df8");
    p.warning = QStringLiteral("#d29922");
    p.caution = QStringLiteral("#f85149");
    return p;
}

namespace {

QString pt(const RenderOptions &o, double factor)
{
    return QString::number(o.basePt * factor, 'f', 1) + QStringLiteral("pt");
}

QString decodeEntity(const QString &e)
{
    // e is like "&amp;" "&#123;" "&#x1F600;"
    if (e.startsWith(QLatin1String("&#"))) {
        bool ok = false;
        uint cp = 0;
        if (e.size() > 3 && (e[2] == u'x' || e[2] == u'X'))
            cp = e.mid(3, e.size() - 4).toUInt(&ok, 16);
        else
            cp = e.mid(2, e.size() - 3).toUInt(&ok, 10);
        if (!ok || cp == 0 || cp > 0x10FFFF)
            return QString(QChar(0xFFFD));
        return QString::fromUcs4(reinterpret_cast<const char32_t *>(&cp), 1);
    }
    static const QHash<QString, QString> named = {
        {QStringLiteral("&amp;"), QStringLiteral("&")},   {QStringLiteral("&lt;"), QStringLiteral("<")},
        {QStringLiteral("&gt;"), QStringLiteral(">")},    {QStringLiteral("&quot;"), QStringLiteral("\"")},
        {QStringLiteral("&apos;"), QStringLiteral("'")},  {QStringLiteral("&nbsp;"), QString(QChar(0xA0))},
        {QStringLiteral("&copy;"), QString(QChar(0xA9))}, {QStringLiteral("&reg;"), QString(QChar(0xAE))},
        {QStringLiteral("&mdash;"), QString(QChar(0x2014))}, {QStringLiteral("&ndash;"), QString(QChar(0x2013))},
        {QStringLiteral("&hellip;"), QString(QChar(0x2026))},
    };
    return named.value(e, e);
}

QString attrToString(const MD_ATTRIBUTE &a)
{
    QString s;
    if (!a.text || a.size == 0)
        return s;
    for (int i = 0; a.substr_offsets[i] < a.size; ++i) {
        const MD_OFFSET b = a.substr_offsets[i];
        const MD_OFFSET e = a.substr_offsets[i + 1];
        const QString part = QString::fromUtf8(a.text + b, qsizetype(e - b));
        switch (a.substr_types[i]) {
        case MD_TEXT_NULLCHAR:
            s += QChar(0xFFFD);
            break;
        case MD_TEXT_ENTITY:
            s += decodeEntity(part);
            break;
        default:
            s += part;
            break;
        }
    }
    return s;
}

QString plainFromHtml(const QString &html)
{
    static const QRegularExpression tags(QStringLiteral("<[^>]*>"));
    QString s = html;
    s.remove(tags);
    s.replace(QLatin1String("&lt;"), QLatin1String("<"));
    s.replace(QLatin1String("&gt;"), QLatin1String(">"));
    s.replace(QLatin1String("&quot;"), QLatin1String("\""));
    s.replace(QLatin1String("&#39;"), QLatin1String("'"));
    s.replace(QLatin1String("&#x2009;"), QString());
    s.replace(QLatin1String("&nbsp;"), QLatin1String(" "));
    s.replace(QLatin1String("&amp;"), QLatin1String("&"));
    return s.simplified();
}

struct ListState {
    bool ordered = false;
    unsigned start = 1;
    bool allTasks = true;
    bool anyItem = false;
};

class Renderer
{
public:
    explicit Renderer(const RenderOptions &o)
        : o(o), p(o.pal)
    {
        bufs.append(QString());
    }

    RenderOptions o;
    const MdPalette &p;

    QStringList bufs;
    QString &out() { return bufs.last(); }
    void push() { bufs.append(QString()); }
    QString pop() { return bufs.takeLast(); }

    bool inCodeBlock = false;
    bool codeFenced = false;
    QString codeLang;
    QString codeText;

    bool inMath = false;
    bool mathDisplay = false;
    QString mathText;

    int imgDepth = 0;
    QStringList imgSrc;
    QStringList imgTitle;
    int linkDepth = 0;

    int headingLevel = 0;
    bool inTbody = false;
    int bodyRow = 0;
    QList<MD_ALIGN> dummy;

    QList<ListState> lists;
    QStringList admonitions;
#ifdef MD_FLAG_FOOTNOTES
    QList<unsigned> footnoteIds;
    QList<MD_SPAN_FOOTNOTE_REF_DETAIL> footnoteRefs;
#endif

    QList<TocEntry> toc;
    QHash<QString, int> slugCount;
    QHash<QString, QImage> mathImages;
    int mathCounter = 0;
    bool hasImages = false;

    // ---------------------------------------------------------------- helpers
    QString ruleHtml(int topMargin, int bottomMargin, int heightPx = 1) const
    {
        return QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" "
                              "style=\"margin-top:%1px; margin-bottom:%2px; border-style:none;\">"
                              "<tr><td height=\"%3\" bgcolor=\"%4\" style=\"font-size:%3px;\"></td></tr></table>")
            .arg(topMargin)
            .arg(bottomMargin)
            .arg(heightPx)
            .arg(p.rule);
    }

    QString codeBox(const QString &bodyHtml, const QString &label)
    {
        QString h;
        h += QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" bgcolor=\"") + p.codeBg +
             QStringLiteral("\" style=\"margin-top:2px; margin-bottom:14px; border-style:none;\">");
        if (!label.isEmpty()) {
            h += QStringLiteral("<tr><td align=\"right\" style=\"padding:6px 10px 0px 10px; color:") + p.muted +
                 QStringLiteral("; font-size:") + pt(o, 0.75) + QStringLiteral(";\">") + label.toHtmlEscaped() +
                 QStringLiteral("</td></tr>");
        }
        h += QStringLiteral("<tr><td style=\"padding:") +
             (label.isEmpty() ? QStringLiteral("12px 14px 12px 14px") : QStringLiteral("0px 14px 12px 14px")) +
             QStringLiteral(";\"><pre style=\"white-space:pre-wrap; margin:0px;\">") + bodyHtml +
             QStringLiteral("</pre></td></tr></table>");
        return h;
    }

    QString sideBox(const QString &bar, const QString &innerHtml, const QString &textColor = QString())
    {
        QString h;
        h += QStringLiteral("<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" "
                            "style=\"margin-top:2px; margin-bottom:14px; border-style:none;\"><tr>");
        h += QStringLiteral("<td width=\"4\" bgcolor=\"") + bar + QStringLiteral("\"></td>");
        h += QStringLiteral("<td style=\"padding:4px 4px 0px 14px;");
        if (!textColor.isEmpty())
            h += QStringLiteral(" color:") + textColor + u';';
        h += QStringLiteral("\">") + innerHtml + QStringLiteral("</td></tr></table>");
        return h;
    }

    QString finishCodeHtml(QString code, const QString &lang)
    {
        while (code.endsWith(u'\n'))
            code.chop(1);
        return CodeHighlighter::toHtml(code, lang, p.dark);
    }

    // -------------------------------------------------------------- callbacks
    void enterBlock(MD_BLOCKTYPE type, void *detail)
    {
        switch (type) {
        case MD_BLOCK_DOC:
            break;
        case MD_BLOCK_QUOTE:
            push();
            break;
        case MD_BLOCK_UL:
        case MD_BLOCK_OL: {
            ListState ls;
            ls.ordered = (type == MD_BLOCK_OL);
            if (ls.ordered)
                ls.start = static_cast<MD_BLOCK_OL_DETAIL *>(detail)->start;
            lists.append(ls);
            push();
            break;
        }
        case MD_BLOCK_LI: {
            auto *d = static_cast<MD_BLOCK_LI_DETAIL *>(detail);
            if (!lists.isEmpty()) {
                lists.last().anyItem = true;
                if (!d->is_task)
                    lists.last().allTasks = false;
            }
            out() += QStringLiteral("<li>");
            if (d->is_task) {
                const bool checked = (d->task_mark == 'x' || d->task_mark == 'X');
                out() += checked ? QStringLiteral("<span style=\"color:") + p.tip +
                                       QStringLiteral(";\">&#x2611;</span>&nbsp;")
                                 : QStringLiteral("<span style=\"color:") + p.muted +
                                       QStringLiteral(";\">&#x2610;</span>&nbsp;");
            }
            break;
        }
        case MD_BLOCK_HR:
            out() += ruleHtml(12, 16, 2);
            break;
        case MD_BLOCK_H:
            headingLevel = int(static_cast<MD_BLOCK_H_DETAIL *>(detail)->level);
            push();
            break;
        case MD_BLOCK_CODE: {
            auto *d = static_cast<MD_BLOCK_CODE_DETAIL *>(detail);
            inCodeBlock = true;
            codeFenced = d->fence_char != 0;
            codeLang = attrToString(d->lang);
            codeText.clear();
            break;
        }
        case MD_BLOCK_HTML:
            break;
        case MD_BLOCK_P:
            out() += QStringLiteral("<p>");
            break;
        case MD_BLOCK_TABLE:
            bodyRow = 0;
            out() += QStringLiteral("<table cellspacing=\"0\" cellpadding=\"6\" border=\"1\" "
                                    "style=\"border-collapse:collapse; border-style:solid; border-color:") +
                     p.border + QStringLiteral("; margin-top:2px; margin-bottom:14px;\">");
            break;
        case MD_BLOCK_THEAD:
            out() += QStringLiteral("<thead>");
            break;
        case MD_BLOCK_TBODY:
            inTbody = true;
            out() += QStringLiteral("<tbody>");
            break;
        case MD_BLOCK_TR:
            if (inTbody && (bodyRow % 2 == 1))
                out() += QStringLiteral("<tr bgcolor=\"") + p.stripeBg + QStringLiteral("\">");
            else
                out() += QStringLiteral("<tr>");
            break;
        case MD_BLOCK_TH:
        case MD_BLOCK_TD: {
            auto *d = static_cast<MD_BLOCK_TD_DETAIL *>(detail);
            const bool th = (type == MD_BLOCK_TH);
            QString tag = th ? QStringLiteral("<th") : QStringLiteral("<td");
            switch (d->align) {
            case MD_ALIGN_LEFT:
                tag += QStringLiteral(" align=\"left\"");
                break;
            case MD_ALIGN_CENTER:
                tag += QStringLiteral(" align=\"center\"");
                break;
            case MD_ALIGN_RIGHT:
                tag += QStringLiteral(" align=\"right\"");
                break;
            default:
                if (th)
                    tag += QStringLiteral(" align=\"left\"");
                break;
            }
            if (th)
                tag += QStringLiteral(" bgcolor=\"") + p.headBg + u'"';
            tag += QStringLiteral(" style=\"padding:6px 12px 6px 12px;\">");
            out() += tag;
            break;
        }
#ifdef MD_FLAG_FOOTNOTES
        case MD_BLOCK_FOOTNOTE_DEF_SECTION:
            out() += ruleHtml(18, 10, 1) + QStringLiteral("<div style=\"font-size:") + pt(o, 0.88) +
                     QStringLiteral(";\">");
            break;
        case MD_BLOCK_FOOTNOTE_DEF:
            footnoteIds.append(static_cast<MD_BLOCK_FOOTNOTE_DEF_DETAIL *>(detail)->id);
            push();
            break;
#endif
#ifdef MD_FLAG_ADMONITIONS
        case MD_BLOCK_ADMONITION:
            admonitions.append(attrToString(static_cast<MD_BLOCK_ADMONITION_DETAIL *>(detail)->type).toLower());
            push();
            break;
#endif
        default:
            break;
        }
    }

    void leaveBlock(MD_BLOCKTYPE type, void *detail)
    {
        Q_UNUSED(detail);
        switch (type) {
        case MD_BLOCK_QUOTE: {
            const QString inner = pop();
            out() += sideBox(p.border, inner, p.muted);
            break;
        }
        case MD_BLOCK_UL:
        case MD_BLOCK_OL: {
            const QString inner = pop();
            const ListState ls = lists.takeLast();
            QString open;
            if (ls.ordered) {
                open = QStringLiteral("<ol");
                if (ls.start != 1)
                    open += QStringLiteral(" start=\"") + QString::number(ls.start) + u'"';
            } else {
                open = QStringLiteral("<ul");
            }
            if (ls.anyItem && ls.allTasks)
                open += QStringLiteral(" style=\"list-style-type:none; margin-left:-16px;\"");
            open += u'>';
            out() += open + inner + (ls.ordered ? QStringLiteral("</ol>") : QStringLiteral("</ul>"));
            break;
        }
        case MD_BLOCK_LI:
            out() += QStringLiteral("</li>");
            break;
        case MD_BLOCK_H: {
            const QString inner = pop();
            const QString plain = plainFromHtml(inner);
            QString slug = MarkdownRenderer::slugify(plain);
            const int n = slugCount.value(slug, 0);
            slugCount[slug] = n + 1;
            if (n > 0)
                slug += u'-' + QString::number(n);
            toc.append({headingLevel, plain, slug});
            const QString lvl = QString::number(headingLevel);
            out() += QStringLiteral("<h") + lvl + QStringLiteral("><a name=\"") + slug.toHtmlEscaped() +
                     QStringLiteral("\"></a>") + inner + QStringLiteral("</h") + lvl + u'>';
            if (headingLevel <= 2)
                out() += ruleHtml(2, 12, 1);
            headingLevel = 0;
            break;
        }
        case MD_BLOCK_CODE: {
            inCodeBlock = false;
            QString lang = codeLang.trimmed();
            const QString key = lang.toLower();
            QString label = lang;
            if (key == QLatin1String("mermaid") || key == QLatin1String("plantuml"))
                label += QStringLiteral(" (diagram source)");
            out() += codeBox(finishCodeHtml(codeText, lang), label);
            break;
        }
        case MD_BLOCK_P:
            out() += QStringLiteral("</p>");
            break;
        case MD_BLOCK_TABLE:
            out() += QStringLiteral("</table>");
            break;
        case MD_BLOCK_THEAD:
            out() += QStringLiteral("</thead>");
            break;
        case MD_BLOCK_TBODY:
            inTbody = false;
            out() += QStringLiteral("</tbody>");
            break;
        case MD_BLOCK_TR:
            if (inTbody)
                ++bodyRow;
            out() += QStringLiteral("</tr>");
            break;
        case MD_BLOCK_TH:
            out() += QStringLiteral("</th>");
            break;
        case MD_BLOCK_TD:
            out() += QStringLiteral("</td>");
            break;
#ifdef MD_FLAG_FOOTNOTES
        case MD_BLOCK_FOOTNOTE_DEF_SECTION:
            out() += QStringLiteral("</div>");
            break;
        case MD_BLOCK_FOOTNOTE_DEF: {
            QString inner = pop();
            const QString id = QString::number(footnoteIds.takeLast());
            const QString marker = QStringLiteral("<a name=\"fn-") + id + QStringLiteral("\"></a><b>") + id +
                                   QStringLiteral(".</b>&nbsp;");
            const QString back = QStringLiteral("&nbsp;<a href=\"#fnref-") + id + QStringLiteral("\">&#x21A9;</a>");
            if (inner.startsWith(QLatin1String("<p>"))) {
                inner.insert(3, marker);
                const qsizetype last = inner.lastIndexOf(QLatin1String("</p>"));
                if (last >= 0)
                    inner.insert(last, back);
                else
                    inner += back;
                out() += inner;
            } else {
                out() += QStringLiteral("<p>") + marker + inner + back + QStringLiteral("</p>");
            }
            break;
        }
#endif
#ifdef MD_FLAG_ADMONITIONS
        case MD_BLOCK_ADMONITION: {
            const QString inner = pop();
            const QString kind = admonitions.takeLast();
            QString color = p.note, icon = QStringLiteral("&#x2139;&#xFE0F;"), title = QStringLiteral("Note");
            if (kind == QLatin1String("tip")) {
                color = p.tip;
                icon = QStringLiteral("&#x1F4A1;");
                title = QStringLiteral("Tip");
            } else if (kind == QLatin1String("important")) {
                color = p.important;
                icon = QStringLiteral("&#x2757;");
                title = QStringLiteral("Important");
            } else if (kind == QLatin1String("warning")) {
                color = p.warning;
                icon = QStringLiteral("&#x26A0;&#xFE0F;");
                title = QStringLiteral("Warning");
            } else if (kind == QLatin1String("caution")) {
                color = p.caution;
                icon = QStringLiteral("&#x1F6D1;");
                title = QStringLiteral("Caution");
            }
            const QString head = QStringLiteral("<p style=\"color:") + color +
                                 QStringLiteral("; font-weight:600; margin-bottom:6px;\">") + icon +
                                 QStringLiteral("&nbsp;") + title + QStringLiteral("</p>");
            out() += sideBox(color, head + inner);
            break;
        }
#endif
        default:
            break;
        }
    }

    void enterSpan(MD_SPANTYPE type, void *detail)
    {
        switch (type) {
        case MD_SPAN_EM:
            out() += QStringLiteral("<i>");
            break;
        case MD_SPAN_STRONG:
            out() += QStringLiteral("<b>");
            break;
        case MD_SPAN_A: {
            auto *d = static_cast<MD_SPAN_A_DETAIL *>(detail);
            QString href = attrToString(d->href);
            if (d->is_autolink && !href.contains(QLatin1String("://")) && !href.startsWith(QLatin1String("mailto:"))) {
                if (href.contains(u'@'))
                    href.prepend(QStringLiteral("mailto:"));
                else
                    href.prepend(QStringLiteral("http://"));
            }
            QString tag = QStringLiteral("<a href=\"") + href.toHtmlEscaped() + u'"';
            const QString title = attrToString(d->title);
            if (!title.isEmpty())
                tag += QStringLiteral(" title=\"") + title.toHtmlEscaped() + u'"';
            out() += tag + u'>';
            ++linkDepth;
            break;
        }
        case MD_SPAN_IMG: {
            auto *d = static_cast<MD_SPAN_IMG_DETAIL *>(detail);
            imgSrc.append(attrToString(d->src));
            imgTitle.append(attrToString(d->title));
            ++imgDepth;
            push();
            break;
        }
        case MD_SPAN_CODE:
            if (headingLevel > 0)
                out() += QStringLiteral("<code style=\"background-color:") + p.inlineCodeBg + QStringLiteral(";\">");
            else
                out() += QStringLiteral("<code style=\"background-color:") + p.inlineCodeBg +
                         QStringLiteral(";\">&#x2009;");
            break;
#ifdef MD_FLAG_INSERT
        case MD_SPAN_INS:
#endif
        case MD_SPAN_U:
            out() += QStringLiteral("<u>");
            break;
        case MD_SPAN_DEL:
            out() += QStringLiteral("<s>");
            break;
        case MD_SPAN_LATEXMATH:
        case MD_SPAN_LATEXMATH_DISPLAY:
            inMath = true;
            mathDisplay = (type == MD_SPAN_LATEXMATH_DISPLAY);
            mathText.clear();
            break;
        case MD_SPAN_WIKILINK: {
            auto *d = static_cast<MD_SPAN_WIKILINK_DETAIL *>(detail);
            out() += QStringLiteral("<a href=\"wiki:") + attrToString(d->target).toHtmlEscaped() +
                     QStringLiteral("\">");
            ++linkDepth;
            break;
        }
#ifdef MD_FLAG_SPOILERS
        case MD_SPAN_SPOILER:
            out() += QStringLiteral("<span style=\"background-color:") + p.border + QStringLiteral("; color:") +
                     p.border + QStringLiteral(";\">");
            break;
#endif
#ifdef MD_FLAG_SUPERSCRIPTS
        case MD_SPAN_SUPERSCRIPT:
            out() += QStringLiteral("<sup>");
            break;
#endif
#ifdef MD_FLAG_SUBSCRIPTS
        case MD_SPAN_SUBSCRIPT:
            out() += QStringLiteral("<sub>");
            break;
#endif
#ifdef MD_FLAG_FOOTNOTES
        case MD_SPAN_FOOTNOTE_REF:
            footnoteRefs.append(*static_cast<MD_SPAN_FOOTNOTE_REF_DETAIL *>(detail));
            push();
            break;
#endif
#ifdef MD_FLAG_HIGHLIGHT
        case MD_SPAN_MARK:
            out() += QStringLiteral("<span style=\"background-color:") + p.markBg + QStringLiteral(";\">");
            break;
#endif
        default:
            break;
        }
    }

    void leaveSpan(MD_SPANTYPE type, void *detail)
    {
        Q_UNUSED(detail);
        switch (type) {
        case MD_SPAN_EM:
            out() += QStringLiteral("</i>");
            break;
        case MD_SPAN_STRONG:
            out() += QStringLiteral("</b>");
            break;
        case MD_SPAN_A:
        case MD_SPAN_WIKILINK:
            out() += QStringLiteral("</a>");
            --linkDepth;
            break;
        case MD_SPAN_IMG: {
            const QString alt = plainFromHtml(pop());
            const QString src = imgSrc.takeLast();
            const QString title = imgTitle.takeLast();
            --imgDepth;
            if (imgDepth > 0) {
                out() += alt.toHtmlEscaped();
                break;
            }
            hasImages = true;
            QString tag = QStringLiteral("<img src=\"") + src.toHtmlEscaped() + QStringLiteral("\" alt=\"") +
                          alt.toHtmlEscaped() + u'"';
            if (!title.isEmpty())
                tag += QStringLiteral(" title=\"") + title.toHtmlEscaped() + u'"';
            out() += tag + u'>';
            break;
        }
        case MD_SPAN_CODE:
            out() += (headingLevel > 0) ? QStringLiteral("</code>") : QStringLiteral("&#x2009;</code>");
            break;
#ifdef MD_FLAG_INSERT
        case MD_SPAN_INS:
#endif
        case MD_SPAN_U:
            out() += QStringLiteral("</u>");
            break;
        case MD_SPAN_DEL:
            out() += QStringLiteral("</s>");
            break;
        case MD_SPAN_LATEXMATH:
        case MD_SPAN_LATEXMATH_DISPLAY: {
            inMath = false;
            const QString raw = mathText.trimmed();
            const auto rendered = MathRenderer::renderImage(raw, mathDisplay, o);
            if (rendered.ok) {
                const QString key = QStringLiteral("math://formula/%1").arg(mathCounter++);
                mathImages.insert(key, rendered.image);
                const QString esc = raw.toHtmlEscaped();
                if (mathDisplay) {
                    out() += QStringLiteral(
                                 "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" bgcolor=\"%1\" "
                                 "style=\"margin-top:6px; margin-bottom:14px; border-style:none;\">"
                                 "<tr><td align=\"center\" style=\"padding:10px 14px;\">"
                                 "<img src=\"%2\" alt=\"%3\" title=\"%3\">"
                                 "</td></tr></table>")
                                 .arg(p.codeBg, key, esc);
                } else {
                    out() += QStringLiteral("<img src=\"%1\" alt=\"%2\" title=\"%2\" "
                                            "style=\"vertical-align:middle;\">")
                                 .arg(key, esc);
                }
            } else if (!raw.isEmpty()) {
                out() += QStringLiteral("<i>") + raw.toHtmlEscaped() + QStringLiteral("</i>");
            }
            break;
        }
#ifdef MD_FLAG_SPOILERS
        case MD_SPAN_SPOILER:
#endif
#ifdef MD_FLAG_HIGHLIGHT
        case MD_SPAN_MARK:
#endif
#if defined(MD_FLAG_SPOILERS) || defined(MD_FLAG_HIGHLIGHT)
            out() += QStringLiteral("</span>");
            break;
#endif
#ifdef MD_FLAG_SUPERSCRIPTS
        case MD_SPAN_SUPERSCRIPT:
            out() += QStringLiteral("</sup>");
            break;
#endif
#ifdef MD_FLAG_SUBSCRIPTS
        case MD_SPAN_SUBSCRIPT:
            out() += QStringLiteral("</sub>");
            break;
#endif
#ifdef MD_FLAG_FOOTNOTES
        case MD_SPAN_FOOTNOTE_REF: {
            pop();
            const MD_SPAN_FOOTNOTE_REF_DETAIL d = footnoteRefs.takeLast();
            const QString id = QString::number(d.id);
            QString anchor;
            if (d.ref_id <= 1)
                anchor = QStringLiteral("<a name=\"fnref-") + id + QStringLiteral("\"></a>");
            out() += anchor + QStringLiteral("<sup><a href=\"#fn-") + id + QStringLiteral("\">[") + id +
                     QStringLiteral("]</a></sup>");
            break;
        }
#endif
        default:
            break;
        }
    }

    void text(MD_TEXTTYPE type, const MD_CHAR *text, MD_SIZE size)
    {
        if (inCodeBlock) {
            if (type == MD_TEXT_NULLCHAR)
                codeText += QChar(0xFFFD);
            else
                codeText += QString::fromUtf8(text, qsizetype(size));
            return;
        }
        if (inMath) {
            if (type == MD_TEXT_BR || type == MD_TEXT_SOFTBR)
                mathText += u' ';
            else if (type == MD_TEXT_NULLCHAR)
                mathText += QChar(0xFFFD);
            else
                mathText += QString::fromUtf8(text, qsizetype(size));
            return;
        }
        switch (type) {
        case MD_TEXT_NULLCHAR:
            out() += QChar(0xFFFD);
            break;
        case MD_TEXT_BR:
            out() += imgDepth ? QStringLiteral(" ") : QStringLiteral("<br>");
            break;
        case MD_TEXT_SOFTBR:
            out() += u' ';
            break;
        case MD_TEXT_ENTITY:
        case MD_TEXT_HTML:
            out() += QString::fromUtf8(text, qsizetype(size));
            break;
        default:
            out() += QString::fromUtf8(text, qsizetype(size)).toHtmlEscaped();
            break;
        }
    }
};

int cbEnterBlock(MD_BLOCKTYPE t, void *d, void *u)
{
    static_cast<Renderer *>(u)->enterBlock(t, d);
    return 0;
}
int cbLeaveBlock(MD_BLOCKTYPE t, void *d, void *u)
{
    static_cast<Renderer *>(u)->leaveBlock(t, d);
    return 0;
}
int cbEnterSpan(MD_SPANTYPE t, void *d, void *u)
{
    static_cast<Renderer *>(u)->enterSpan(t, d);
    return 0;
}
int cbLeaveSpan(MD_SPANTYPE t, void *d, void *u)
{
    static_cast<Renderer *>(u)->leaveSpan(t, d);
    return 0;
}
int cbText(MD_TEXTTYPE t, const MD_CHAR *s, MD_SIZE n, void *u)
{
    static_cast<Renderer *>(u)->text(t, s, n);
    return 0;
}

// md4c does not keep its enum numbering stable across releases that share the
// libmd4c.so.0 SONAME: 0.6 inserted MD_SPAN_INS before MD_SPAN_DEL. A plugin
// built against one header and run with the other library would mix up span
// types and dereference a null detail pointer. Parse a tiny probe document
// once and check that the loaded library reports the IDs this build expects.
struct AbiProbe {
    QList<int> blocks;
    QList<int> spans;
};

bool md4cAbiMatches()
{
    static const bool ok = [] {
        static const char doc[] =
            "# h\n\n> q\n\n- u\n\n1. o\n\n---\n\n    c\n\n<div>\n</div>\n\n|a|b|\n|-|-|\n|c|d|\n\n"
            "*e* **s** [a](u) ![i](u) `c` ~~d~~ $m$ $$M$$ [[w]]"
#ifdef MD_FLAG_INSERT
            " ++n++"
#endif
#ifdef MD_FLAG_SPOILERS
            " ||s||"
#endif
#ifdef MD_FLAG_SUPERSCRIPTS
            " ^p^"
#endif
#ifdef MD_FLAG_HIGHLIGHT
            " ==k=="
#endif
            "\n"
#ifdef MD_FLAG_ADMONITIONS
            "\n> [!NOTE]\n> x\n"
#endif
            ;

        QList<int> blocks = {MD_BLOCK_DOC,   MD_BLOCK_H,     MD_BLOCK_QUOTE, MD_BLOCK_P,    MD_BLOCK_UL,   MD_BLOCK_LI,
                             MD_BLOCK_OL,    MD_BLOCK_LI,    MD_BLOCK_HR,    MD_BLOCK_CODE, MD_BLOCK_HTML, MD_BLOCK_TABLE,
                             MD_BLOCK_THEAD, MD_BLOCK_TR,    MD_BLOCK_TH,    MD_BLOCK_TH,   MD_BLOCK_TBODY, MD_BLOCK_TR,
                             MD_BLOCK_TD,    MD_BLOCK_TD,    MD_BLOCK_P};
        QList<int> spans = {MD_SPAN_EM,  MD_SPAN_STRONG,    MD_SPAN_A,                 MD_SPAN_IMG,     MD_SPAN_CODE,
                            MD_SPAN_DEL, MD_SPAN_LATEXMATH, MD_SPAN_LATEXMATH_DISPLAY, MD_SPAN_WIKILINK};

        MD_PARSER parser{};
        parser.abi_version = 0;
        parser.flags = MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_LATEXMATHSPANS | MD_FLAG_WIKILINKS;
#ifdef MD_FLAG_INSERT
        parser.flags |= MD_FLAG_INSERT;
        spans.append(MD_SPAN_INS);
#endif
#ifdef MD_FLAG_SPOILERS
        parser.flags |= MD_FLAG_SPOILERS;
        spans.append(MD_SPAN_SPOILER);
#endif
#ifdef MD_FLAG_SUPERSCRIPTS
        parser.flags |= MD_FLAG_SUPERSCRIPTS;
        spans.append(MD_SPAN_SUPERSCRIPT);
#endif
#ifdef MD_FLAG_HIGHLIGHT
        parser.flags |= MD_FLAG_HIGHLIGHT;
        spans.append(MD_SPAN_MARK);
#endif
#ifdef MD_FLAG_ADMONITIONS
        parser.flags |= MD_FLAG_ADMONITIONS;
        blocks.append(MD_BLOCK_ADMONITION);
        blocks.append(MD_BLOCK_P);
#endif
        parser.enter_block = [](MD_BLOCKTYPE t, void *, void *u) -> int {
            static_cast<AbiProbe *>(u)->blocks.append(int(t));
            return 0;
        };
        parser.leave_block = [](MD_BLOCKTYPE, void *, void *) -> int { return 0; };
        parser.enter_span = [](MD_SPANTYPE t, void *, void *u) -> int {
            static_cast<AbiProbe *>(u)->spans.append(int(t));
            return 0;
        };
        parser.leave_span = [](MD_SPANTYPE, void *, void *) -> int { return 0; };
        parser.text = [](MD_TEXTTYPE, const MD_CHAR *, MD_SIZE, void *) -> int { return 0; };

        AbiProbe probe;
        if (md_parse(doc, MD_SIZE(sizeof(doc) - 1), &parser, &probe) != 0)
            return false;
        const bool match = (probe.blocks == blocks && probe.spans == spans);
        if (!match)
            qWarning("dc-mdview: the loaded libmd4c does not match the md4c headers this plugin was built with; "
                     "rebuild the plugin against the installed md4c.");
        return match;
    }();
    return ok;
}

// True if the text between the `---` fences plausibly is a YAML mapping: it
// starts right after the opening fence and its first significant line is an
// unindented `key:`. Keeps a document that merely opens with a thematic break
// from being swallowed as front matter.
bool looksLikeYamlMapping(const QByteArray &yaml)
{
    const QList<QByteArray> lines = yaml.split('\n');
    if (lines.first().trimmed().isEmpty())
        return false;
    for (const QByteArray &raw : lines) {
        const QByteArray line = raw.trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        if (raw.startsWith(' ') || raw.startsWith('\t'))
            return false;
        const qsizetype colon = line.indexOf(':');
        return colon > 0 && (colon + 1 == line.size() || line.at(colon + 1) == ' ' || line.at(colon + 1) == '\t');
    }
    return false;
}

// Returns the byte offset where the Markdown body starts after YAML front
// matter, or 0 if there is none. `yaml` receives the front matter text.
qsizetype splitFrontMatter(const QByteArray &d, QByteArray &yaml)
{
    if (!d.startsWith("---\n") && !d.startsWith("---\r\n"))
        return 0;
    const qsizetype bodyStart = d.indexOf('\n') + 1;
    qsizetype pos = bodyStart;
    while (pos < d.size()) {
        qsizetype eol = d.indexOf('\n', pos);
        if (eol < 0)
            eol = d.size();
        QByteArray line = d.mid(pos, eol - pos);
        if (line.endsWith('\r'))
            line.chop(1);
        if (line == "---" || line == "...") {
            const QByteArray block = d.mid(bodyStart, pos - bodyStart);
            if (!looksLikeYamlMapping(block))
                return 0; // e.g. a document that opens with a thematic break
            yaml = block;
            return qMin(eol + 1, d.size());
        }
        pos = eol + 1;
        if (pos - bodyStart > 64 * 1024)
            break; // not front matter
    }
    return 0;
}

} // namespace

QString MarkdownRenderer::slugify(const QString &text)
{
    QString s;
    s.reserve(text.size());
    for (const QChar ch : text.toLower()) {
        if (ch.isLetterOrNumber() || ch == u'-' || ch == u'_')
            s += ch;
        else if (ch.isSpace())
            s += u'-';
    }
    return s;
}

QString MarkdownRenderer::styleSheet(const RenderOptions &o)
{
    const MdPalette &p = o.pal;
    QString css;
    css += QStringLiteral("body { color:%1; background-color:%2; font-family:'%3'; font-size:%4; }\n")
               .arg(p.fg, p.bg, o.bodyFamily, pt(o, 1.0));
    css += QStringLiteral("p, li, td, th, div { color:%1; }\n").arg(p.fg);
    css += QStringLiteral("p { margin-top:0px; margin-bottom:10px; line-height:145%; }\n");
    css += QStringLiteral("li { margin-bottom:3px; line-height:140%; }\n");
    css += QStringLiteral("ul, ol { margin-top:0px; margin-bottom:10px; }\n");
    css += QStringLiteral("a { color:%1; text-decoration:none; }\n").arg(p.link);
    css += QStringLiteral("h1 { color:%1; font-size:%2; font-weight:600; margin-top:20px; margin-bottom:4px; }\n")
               .arg(p.fg, pt(o, 2.0));
    css += QStringLiteral("h2 { color:%1; font-size:%2; font-weight:600; margin-top:20px; margin-bottom:4px; }\n")
               .arg(p.fg, pt(o, 1.5));
    css += QStringLiteral("h3 { color:%1; font-size:%2; font-weight:600; margin-top:18px; margin-bottom:8px; }\n")
               .arg(p.fg, pt(o, 1.25));
    css += QStringLiteral("h4 { color:%1; font-size:%2; font-weight:600; margin-top:16px; margin-bottom:8px; }\n")
               .arg(p.fg, pt(o, 1.0));
    css += QStringLiteral("h5 { color:%1; font-size:%2; font-weight:600; margin-top:14px; margin-bottom:8px; }\n")
               .arg(p.fg, pt(o, 0.9));
    css += QStringLiteral("h6 { color:%1; font-size:%2; font-weight:600; margin-top:14px; margin-bottom:8px; }\n")
               .arg(p.muted, pt(o, 0.85));
    css += QStringLiteral("pre, code, tt, kbd, samp { font-family:'%1'; font-size:%2; color:%3; }\n")
               .arg(o.monoFamily, pt(o, 0.9), p.fg);
    css += QStringLiteral("h1 code { font-size:%1; }\n").arg(pt(o, 1.65));
    css += QStringLiteral("h2 code { font-size:%1; }\n").arg(pt(o, 1.25));
    css += QStringLiteral("h3 code { font-size:%1; }\n").arg(pt(o, 1.08));
    css += QStringLiteral("pre { margin:0px; line-height:135%; }\n");
    css += QStringLiteral("th { font-weight:600; }\n");
    css += QStringLiteral("kbd { background-color:%1; color:%2; font-weight:600; }\n").arg(p.inlineCodeBg, p.fg);
    return css;
}

RenderResult MarkdownRenderer::render(const QByteArray &utf8, const RenderOptions &opt)
{
    Renderer r(opt);

    if (!md4cAbiMatches()) {
        // Interpreting callbacks from a mismatched libmd4c would garble the
        // document or crash the host, so show the source with an explanation.
        RenderResult res = renderSource(utf8, opt);
        const QString notice =
            r.sideBox(opt.pal.caution,
                      QStringLiteral("<p style=\"color:") + opt.pal.caution +
                          QStringLiteral("; font-weight:600; margin-bottom:6px;\">Incompatible md4c library</p>"
                                         "<p>dc-mdview was built against md4c headers that do not match the "
                                         "libmd4c loaded at run time (md4c changed its ABI without renaming the "
                                         "library). Rebuild the plugin against the installed md4c. The Markdown "
                                         "source is shown instead.</p>"));
        const QLatin1String bodyTag("<body>");
        res.html.insert(res.html.indexOf(bodyTag) + bodyTag.size(), notice);
        return res;
    }

    QByteArray yaml;
    const qsizetype bodyStart = splitFrontMatter(utf8, yaml);
    if (bodyStart > 0) {
        r.out() += r.codeBox(r.finishCodeHtml(QString::fromUtf8(yaml), QStringLiteral("yaml")),
                             QStringLiteral("front matter"));
    }

    MD_PARSER parser{};
    parser.abi_version = 0;
    parser.flags = MD_DIALECT_GITHUB | MD_FLAG_LATEXMATHSPANS | MD_FLAG_WIKILINKS;
#ifdef MD_FLAG_HIGHLIGHT
    parser.flags |= MD_FLAG_HIGHLIGHT;
#endif
#ifdef MD_FLAG_SUPERSCRIPTS
    parser.flags |= MD_FLAG_SUPERSCRIPTS;
#endif
#ifdef MD_FLAG_SUBSCRIPTS
    parser.flags |= MD_FLAG_SUBSCRIPTS;
#endif
#ifdef MD_FLAG_SPOILERS
    parser.flags |= MD_FLAG_SPOILERS;
#endif
#ifdef MD_FLAG_INSERT
    parser.flags |= MD_FLAG_INSERT;
#endif
    parser.enter_block = cbEnterBlock;
    parser.leave_block = cbLeaveBlock;
    parser.enter_span = cbEnterSpan;
    parser.leave_span = cbLeaveSpan;
    parser.text = cbText;

    const char *data = utf8.constData() + bodyStart;
    const MD_SIZE size = MD_SIZE(utf8.size() - bodyStart);
    md_parse(data, size, &parser, &r);

    // Collapse any unbalanced buffers (should not happen).
    while (r.bufs.size() > 1) {
        const QString s = r.pop();
        r.out() += s;
    }

    RenderResult res;
    res.html = QStringLiteral("<html><body>") + r.out() + QStringLiteral("</body></html>");
    res.toc = r.toc;
    res.mathImages = std::move(r.mathImages);
    res.hasImages = r.hasImages || !res.mathImages.isEmpty() || r.out().contains(QLatin1String("<img"), Qt::CaseInsensitive);
    return res;
}

RenderResult MarkdownRenderer::renderSource(const QByteArray &utf8, const RenderOptions &opt)
{
    RenderResult res;
    const QString body = CodeHighlighter::toHtml(QString::fromUtf8(utf8), QStringLiteral("markdown"), opt.pal.dark);
    res.html = QStringLiteral("<html><body><pre style=\"white-space:pre-wrap;\">") + body +
               QStringLiteral("</pre></body></html>");
    return res;
}
