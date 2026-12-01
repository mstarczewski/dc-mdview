#pragma once

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QList>
#include <QString>

struct MdPalette {
    bool dark = false;
    QString bg, fg, muted, border, codeBg, inlineCodeBg, link, headBg, stripeBg, markBg, rule;
    QString note, tip, important, warning, caution;

    static MdPalette lightPalette();
    static MdPalette darkPalette();
};

struct RenderOptions {
    MdPalette pal;
    double basePt = 10.0;
    double dpr = 1.0;
    QString bodyFamily;
    QString monoFamily;
};

struct TocEntry {
    int level = 1;
    QString text;
    QString anchor;
};

struct RenderResult {
    QString html;
    QList<TocEntry> toc;
    QHash<QString, QImage> mathImages;
    bool hasImages = false;
};

namespace MarkdownRenderer {

// Renders UTF-8 Markdown (GFM + extensions) into Qt rich-text compatible HTML.
RenderResult render(const QByteArray &utf8, const RenderOptions &opt);

// Renders the raw Markdown source with syntax highlighting.
RenderResult renderSource(const QByteArray &utf8, const RenderOptions &opt);

// Default style sheet for the QTextDocument.
QString styleSheet(const RenderOptions &opt);

// GitHub-compatible heading slug (without de-duplication suffix).
QString slugify(const QString &text);

} // namespace MarkdownRenderer
