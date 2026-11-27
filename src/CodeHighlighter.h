#pragma once

#include <QString>

namespace CodeHighlighter {

// Returns HTML-escaped code with inline color spans (no <pre> wrapper).
// Falls back to plain escaped text when the language is unknown/empty.
QString toHtml(const QString &code, const QString &lang, bool dark);

} // namespace CodeHighlighter
