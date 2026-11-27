#pragma once

#include "MarkdownRenderer.h"

#include <QString>

namespace MathRenderer {

// Renders LaTeX math expression into Qt QTextDocument-compatible rich HTML.
// When `display` is true, renders a centered display math block with stacked
// fractions and larger integral/sum operators.
QString toHtml(const QString &latex, bool display, const RenderOptions &opt);

} // namespace MathRenderer
