#pragma once

#include "MarkdownRenderer.h"

#include <QImage>
#include <QString>

namespace MathRenderer {

struct MathRenderOutput {
    QImage image;
    bool ok = false;
};

// Renders a LaTeX math expression into a crisp HiDPI transparent QImage using
// a TeX-style box layout engine (stacked fractions, limits above/below sums,
// proper integral limits, connected vector square roots, stretchy delimiters,
// matrices, and unary/binary operator spacing).
MathRenderOutput renderImage(const QString &latex, bool display, const RenderOptions &opt);

} // namespace MathRenderer
