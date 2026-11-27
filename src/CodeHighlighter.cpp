#include "CodeHighlighter.h"

#include <KSyntaxHighlighting/AbstractHighlighter>
#include <KSyntaxHighlighting/Definition>
#include <KSyntaxHighlighting/Format>
#include <KSyntaxHighlighting/Repository>
#include <KSyntaxHighlighting/State>
#include <KSyntaxHighlighting/Theme>

#include <QColor>
#include <QHash>

using namespace KSyntaxHighlighting;

namespace {

// Created lazily on first code block and intentionally never destroyed
// (the plugin library lives as long as Double Commander).
Repository &repo()
{
    static Repository *r = new Repository;
    return *r;
}

Theme themeFor(bool dark)
{
    static Theme light, darkTheme;
    Theme &t = dark ? darkTheme : light;
    if (!t.isValid()) {
        t = repo().theme(dark ? QStringLiteral("GitHub Dark") : QStringLiteral("GitHub Light"));
        if (!t.isValid())
            t = repo().defaultTheme(dark ? Repository::DarkTheme : Repository::LightTheme);
    }
    return t;
}

Definition findDefinition(const QString &rawLang)
{
    static QHash<QString, Definition> cache;
    static QHash<QString, Definition> byLowerName;

    QString lang = rawLang.trimmed().toLower();
    if (lang.startsWith(u'{'))
        lang = lang.mid(1);
    if (lang.endsWith(u'}'))
        lang.chop(1);
    if (lang.startsWith(u'.'))
        lang = lang.mid(1);
    if (lang.isEmpty())
        return {};

    auto it = cache.constFind(lang);
    if (it != cache.constEnd())
        return *it;

    static const QHash<QString, QString> aliases = {
        {QStringLiteral("c#"), QStringLiteral("C#")},
        {QStringLiteral("cs"), QStringLiteral("C#")},
        {QStringLiteral("csharp"), QStringLiteral("C#")},
        {QStringLiteral("cpp"), QStringLiteral("C++")},
        {QStringLiteral("c++"), QStringLiteral("C++")},
        {QStringLiteral("cxx"), QStringLiteral("C++")},
        {QStringLiteral("hpp"), QStringLiteral("C++")},
        {QStringLiteral("h"), QStringLiteral("C++")},
        {QStringLiteral("sh"), QStringLiteral("Bash")},
        {QStringLiteral("shell"), QStringLiteral("Bash")},
        {QStringLiteral("bash"), QStringLiteral("Bash")},
        {QStringLiteral("console"), QStringLiteral("Bash")},
        {QStringLiteral("shellsession"), QStringLiteral("Bash")},
        {QStringLiteral("terminal"), QStringLiteral("Bash")},
        {QStringLiteral("zsh"), QStringLiteral("Zsh")},
        {QStringLiteral("fish"), QStringLiteral("Fish")},
        {QStringLiteral("js"), QStringLiteral("JavaScript")},
        {QStringLiteral("mjs"), QStringLiteral("JavaScript")},
        {QStringLiteral("jsx"), QStringLiteral("JavaScript React (JSX)")},
        {QStringLiteral("ts"), QStringLiteral("TypeScript")},
        {QStringLiteral("tsx"), QStringLiteral("TypeScript React (TSX)")},
        {QStringLiteral("py"), QStringLiteral("Python")},
        {QStringLiteral("python3"), QStringLiteral("Python")},
        {QStringLiteral("rb"), QStringLiteral("Ruby")},
        {QStringLiteral("rs"), QStringLiteral("Rust")},
        {QStringLiteral("golang"), QStringLiteral("Go")},
        {QStringLiteral("kt"), QStringLiteral("Kotlin")},
        {QStringLiteral("yml"), QStringLiteral("YAML")},
        {QStringLiteral("jsonc"), QStringLiteral("JSON")},
        {QStringLiteral("json5"), QStringLiteral("JSON")},
        {QStringLiteral("ps1"), QStringLiteral("PowerShell")},
        {QStringLiteral("pwsh"), QStringLiteral("PowerShell")},
        {QStringLiteral("powershell"), QStringLiteral("PowerShell")},
        {QStringLiteral("bat"), QStringLiteral("MS-DOS Batch")},
        {QStringLiteral("cmd"), QStringLiteral("MS-DOS Batch")},
        {QStringLiteral("make"), QStringLiteral("Makefile")},
        {QStringLiteral("makefile"), QStringLiteral("Makefile")},
        {QStringLiteral("dockerfile"), QStringLiteral("Dockerfile")},
        {QStringLiteral("docker"), QStringLiteral("Dockerfile")},
        {QStringLiteral("md"), QStringLiteral("Markdown")},
        {QStringLiteral("markdown"), QStringLiteral("Markdown")},
        {QStringLiteral("diff"), QStringLiteral("Diff")},
        {QStringLiteral("patch"), QStringLiteral("Diff")},
        {QStringLiteral("ini"), QStringLiteral("INI Files")},
        {QStringLiteral("cfg"), QStringLiteral("INI Files")},
        {QStringLiteral("conf"), QStringLiteral("INI Files")},
        {QStringLiteral("toml"), QStringLiteral("TOML")},
        {QStringLiteral("xml"), QStringLiteral("XML")},
        {QStringLiteral("xaml"), QStringLiteral("XML")},
        {QStringLiteral("csproj"), QStringLiteral("XML")},
        {QStringLiteral("html"), QStringLiteral("HTML")},
        {QStringLiteral("htm"), QStringLiteral("HTML")},
        {QStringLiteral("vue"), QStringLiteral("HTML")},
        {QStringLiteral("svg"), QStringLiteral("XML")},
        {QStringLiteral("sql"), QStringLiteral("SQL")},
        {QStringLiteral("pas"), QStringLiteral("Pascal")},
        {QStringLiteral("delphi"), QStringLiteral("Pascal")},
        {QStringLiteral("objectpascal"), QStringLiteral("Pascal")},
        {QStringLiteral("cmake"), QStringLiteral("CMake")},
        {QStringLiteral("tex"), QStringLiteral("LaTeX")},
        {QStringLiteral("latex"), QStringLiteral("LaTeX")},
        {QStringLiteral("math"), QStringLiteral("LaTeX")},
        {QStringLiteral("vb"), QStringLiteral("Visual Basic")},
        {QStringLiteral("fs"), QStringLiteral("FSharp")},
        {QStringLiteral("fsharp"), QStringLiteral("FSharp")},
        {QStringLiteral("hs"), QStringLiteral("Haskell")},
        {QStringLiteral("pl"), QStringLiteral("Perl")},
        {QStringLiteral("nix"), QStringLiteral("Nix")},
        {QStringLiteral("proto"), QStringLiteral("Protobuf")},
        {QStringLiteral("gql"), QStringLiteral("GraphQL")},
        {QStringLiteral("graphql"), QStringLiteral("GraphQL")},
        {QStringLiteral("qml"), QStringLiteral("QML")},
        {QStringLiteral("lua"), QStringLiteral("Lua")},
        {QStringLiteral("dart"), QStringLiteral("Dart")},
        {QStringLiteral("swift"), QStringLiteral("Swift")},
        {QStringLiteral("zig"), QStringLiteral("Zig")},
    };

    Definition def;
    const QString target = aliases.value(lang);
    if (!target.isEmpty())
        def = repo().definitionForName(target);
    if (!def.isValid())
        def = repo().definitionForName(rawLang.trimmed());
    if (!def.isValid())
        def = repo().definitionForFileName(QStringLiteral("file.") + lang);
    if (!def.isValid()) {
        if (byLowerName.isEmpty()) {
            const auto defs = repo().definitions();
            for (const Definition &d : defs) {
                byLowerName.insert(d.name().toLower(), d);
                for (const QString &alt : d.alternativeNames())
                    byLowerName.insert(alt.toLower(), d);
            }
        }
        if (!target.isEmpty())
            def = byLowerName.value(target.toLower());
        if (!def.isValid())
            def = byLowerName.value(lang);
    }
    if (!def.isValid())
        def = repo().definitionForFileName(lang);

    cache.insert(lang, def);
    return def;
}

class HtmlHighlighter final : public AbstractHighlighter
{
public:
    QString run(const QString &code)
    {
        m_out.clear();
        m_out.reserve(code.size() * 2);
        m_normal = QColor(theme().textColor(Theme::Normal));
        State state;
        qsizetype start = 0;
        const qsizetype n = code.size();
        while (start <= n) {
            qsizetype end = code.indexOf(u'\n', start);
            if (end < 0)
                end = n;
            m_line = QStringView(code).mid(start, end - start);
            m_pos = 0;
            state = highlightLine(m_line, state);
            if (m_pos < m_line.size())
                m_out += m_line.mid(m_pos).toString().toHtmlEscaped();
            if (end >= n)
                break;
            m_out += u'\n';
            start = end + 1;
        }
        return m_out;
    }

protected:
    void applyFormat(int offset, int length, const Format &f) override
    {
        if (length <= 0)
            return;
        if (offset > m_pos)
            m_out += m_line.mid(m_pos, offset - m_pos).toString().toHtmlEscaped();

        const Theme t = theme();
        QString style;
        if (f.hasTextColor(t)) {
            const QColor c = f.textColor(t);
            if (c != m_normal)
                style += QStringLiteral("color:") + c.name() + u';';
        }
        if (f.hasBackgroundColor(t) && f.textStyle() != Theme::Normal)
            style += QStringLiteral("background-color:") + f.backgroundColor(t).name() + u';';
        if (f.isBold(t))
            style += QStringLiteral("font-weight:bold;");
        if (f.isItalic(t))
            style += QStringLiteral("font-style:italic;");
        if (f.isUnderline(t))
            style += QStringLiteral("text-decoration:underline;");
        else if (f.isStrikeThrough(t))
            style += QStringLiteral("text-decoration:line-through;");

        const QString txt = m_line.mid(offset, length).toString().toHtmlEscaped();
        if (style.isEmpty())
            m_out += txt;
        else
            m_out += QStringLiteral("<span style=\"") + style + QStringLiteral("\">") + txt +
                     QStringLiteral("</span>");
        m_pos = offset + length;
    }

private:
    QString m_out;
    QStringView m_line;
    qsizetype m_pos = 0;
    QColor m_normal;
};

} // namespace

QString CodeHighlighter::toHtml(const QString &code, const QString &lang, bool dark)
{
    if (lang.trimmed().isEmpty())
        return code.toHtmlEscaped();
    const Definition def = findDefinition(lang);
    if (!def.isValid())
        return code.toHtmlEscaped();

    HtmlHighlighter hl;
    hl.setTheme(themeFor(dark));
    hl.setDefinition(def);
    return hl.run(code);
}
