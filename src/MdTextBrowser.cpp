#include "MdTextBrowser.h"

#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHideEvent>
#include <QImageReader>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QMovie>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainter>
#include <QPalette>
#include <QResizeEvent>
#include <QScrollBar>
#include <QShowEvent>
#include <QStyle>
#include <QSvgRenderer>
#include <QTextDocument>
#include <QTextFrame>
#include <QTimer>
#include <QWheelEvent>

namespace {

constexpr int kMaxColumnPx = 880;
constexpr qint64 kMaxRemoteImageBytes = 10 * 1024 * 1024;
constexpr int kRemoteTimeoutMs = 10000;

bool isHttpUrl(const QUrl &u)
{
    const QString s = u.scheme().toLower();
    return s == QLatin1String("http") || s == QLatin1String("https");
}

bool looksLikeSvg(const QByteArray &data, const QString &hintPath)
{
    if (hintPath.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive) ||
        hintPath.endsWith(QLatin1String(".svgz"), Qt::CaseInsensitive))
        return true;
    const QByteArray head = data.left(512).trimmed().toLower();
    return head.contains("<svg");
}

} // namespace

MdTextBrowser::MdTextBrowser(QWidget *parent)
    : QTextBrowser(parent)
{
    setOpenLinks(false);
    setOpenExternalLinks(false);
    setFrameShape(QFrame::NoFrame);
    setReadOnly(true);
    setTextInteractionFlags(Qt::TextBrowserInteraction);
    setMouseTracking(true);
    document()->setDocumentMargin(0);

    m_linkPreview = new QLabel(this);
    m_linkPreview->setVisible(false);
    m_linkPreview->setAttribute(Qt::WA_TransparentForMouseEvents);

    connect(this, &QTextBrowser::anchorClicked, this, &MdTextBrowser::linkActivated);
    connect(this, QOverload<const QUrl &>::of(&QTextBrowser::highlighted), this, &MdTextBrowser::updateLinkPreview);
}

MdTextBrowser::~MdTextBrowser()
{
    clearImageCaches();
}

void MdTextBrowser::setBaseDir(const QString &dir, const QString &canonicalDir)
{
    m_baseDir = dir;
    m_canonicalBaseDir = canonicalDir.isEmpty() ? dir : canonicalDir;

    QStringList paths;
    if (!m_baseDir.isEmpty())
        paths << m_baseDir;
    if (!m_canonicalBaseDir.isEmpty() && m_canonicalBaseDir != m_baseDir)
        paths << m_canonicalBaseDir;
    setSearchPaths(paths);

    if (!m_baseDir.isEmpty()) {
        QString base = m_baseDir;
        if (!base.endsWith(u'/'))
            base += u'/';
        document()->setBaseUrl(QUrl::fromLocalFile(base));
    }
}

void MdTextBrowser::setPaletteColors(const MdPalette &pal)
{
    m_pal = pal;

    // Explicitly isolate QPalette so Double Commander / KDE Breeze colors never
    // bleed into QTextDocument default text, background, or link colors.
    QPalette qp = palette();
    const QColor bg(pal.bg);
    const QColor fg(pal.fg);
    const QColor link(pal.link);
    const QColor selBg(pal.dark ? QStringLiteral("#264f78") : QStringLiteral("#b6d7ff"));
    qp.setColor(QPalette::Base, bg);
    qp.setColor(QPalette::Window, bg);
    qp.setColor(QPalette::Text, fg);
    qp.setColor(QPalette::WindowText, fg);
    qp.setColor(QPalette::Link, link);
    qp.setColor(QPalette::LinkVisited, link);
    qp.setColor(QPalette::Highlight, selBg);
    qp.setColor(QPalette::HighlightedText, fg);
    setPalette(qp);
    if (viewport())
        viewport()->setPalette(qp);

    setStyleSheet(QStringLiteral("QTextBrowser { background-color: %1; color: %2; border: none; "
                                 "selection-background-color: %3; selection-color: %2; }")
                      .arg(pal.bg, pal.fg, selBg.name()));
    m_linkPreview->setStyleSheet(
        QStringLiteral("QLabel { background-color: %1; color: %2; border: 1px solid %3; "
                       "border-radius: 3px; padding: 2px 6px; font-size: 11px; }")
            .arg(pal.codeBg, pal.muted, pal.border));
}

void MdTextBrowser::setLimitWidth(bool limit)
{
    if (m_limitWidth == limit)
        return;
    m_limitWidth = limit;
    updateColumnMargins();
    rescaleCachedImages(true);
}

void MdTextBrowser::setRemoteImagesEnabled(bool enabled)
{
    m_remoteImages = enabled;
}

void MdTextBrowser::setZoomPercent(int percent)
{
    m_zoom = qBound(30, percent, 400);
    updateColumnMargins();
}

void MdTextBrowser::clearImageCaches()
{
    ++m_loadGeneration;
    for (auto &anim : m_movies) {
        if (anim.movie) {
            anim.movie->stop();
            delete anim.movie;
        }
        delete anim.buffer;
    }
    m_movies.clear();
    m_rawImages.clear();
    m_rawSvgs.clear();
    m_pendingUrls.clear();
    m_failedUrls.clear();
}

int MdTextBrowser::effectiveColumnWidth() const
{
    const int vw = viewport() && viewport()->width() > 40 ? viewport()->width() : width();
    if (vw <= 40)
        return kMaxColumnPx;
    if (m_limitWidth) {
        const int col = qRound(kMaxColumnPx * qMax(1.0, m_zoom / 100.0));
        return qMin(vw - 48, col);
    }
    return qMax(160, vw - 48);
}

int MdTextBrowser::maxImageWidth() const
{
    return qMax(120, effectiveColumnWidth() - 16);
}

void MdTextBrowser::updateColumnMargins()
{
    // Center the reading column via QTextFrameFormat instead of setViewportMargins
    // so viewport() covers 100% of the area and mouse-wheel scrolling works everywhere.
    QTextFrame *root = document() ? document()->rootFrame() : nullptr;
    if (!root)
        return;

    const int vw = viewport() && viewport()->width() > 40 ? viewport()->width() : width();
    int side = 24;
    if (m_limitWidth && vw > 0) {
        const int col = qRound(kMaxColumnPx * qMax(1.0, m_zoom / 100.0));
        if (vw > col + 48)
            side = (vw - col) / 2;
    }

    QTextFrameFormat fmt = root->frameFormat();
    if (qAbs(fmt.leftMargin() - side) > 0.5 || qAbs(fmt.rightMargin() - side) > 0.5 ||
        qAbs(fmt.topMargin() - 20.0) > 0.5 || qAbs(fmt.bottomMargin() - 24.0) > 0.5) {
        fmt.setLeftMargin(side);
        fmt.setRightMargin(side);
        fmt.setTopMargin(20);
        fmt.setBottomMargin(24);
        root->setFrameFormat(fmt);
    }
    repositionLinkPreview();
}

void MdTextBrowser::setMarkdownHtml(const QString &html, const RenderOptions &opt,
                                    const QHash<QString, QImage> &mathImages)
{
    m_hasActiveImages = html.contains(QLatin1String("<img"), Qt::CaseInsensitive);
    for (auto &anim : m_movies) {
        if (!anim.movie)
            continue;
        if (!m_hasActiveImages) {
            if (anim.movie->state() == QMovie::Running)
                anim.movie->setPaused(true);
        } else if (isVisible() && anim.movie->state() == QMovie::Paused) {
            anim.movie->setPaused(false);
        }
    }

    // Evict stale rendered math formulas from previous zoom/theme before adding new ones.
    for (auto it = m_rawImages.begin(); it != m_rawImages.end();) {
        if (it.key().startsWith(QLatin1String("math://")))
            it = m_rawImages.erase(it);
        else
            ++it;
    }

    m_lastImageMaxW = maxImageWidth();
    document()->clear();
    for (auto it = mathImages.constBegin(); it != mathImages.constEnd(); ++it) {
        m_rawImages.insert(it.key(), it.value());
        document()->addResource(QTextDocument::ImageResource, QUrl(it.key()), scaleToFit(it.value()));
    }
    document()->setDocumentMargin(0);
    document()->setDefaultStyleSheet(MarkdownRenderer::styleSheet(opt));
    document()->setHtml(html);

    // document()->setHtml() leaves the text cursor at the END of the inserted
    // content; QTextEdit::showEvent() then calls ensureCursorVisible() and the
    // view jumps to the bottom. Park the cursor at the start of the document.
    QTextCursor startCursor(document());
    startCursor.movePosition(QTextCursor::Start);
    setTextCursor(startCursor);

    updateColumnMargins();
    if (viewport() && viewport()->width() > 40)
        document()->setTextWidth(viewport()->width());
}

QImage MdTextBrowser::renderSvg(const QByteArray &svgData) const
{
    QSvgRenderer svg(svgData);
    if (!svg.isValid())
        return {};
    QSize sz = svg.defaultSize();
    if (!sz.isValid() || sz.isEmpty())
        sz = QSize(320, 120);
    const int maxW = maxImageWidth();
    if (sz.width() > maxW)
        sz.scale(maxW, 100000, Qt::KeepAspectRatio);
    const qreal dpr = qMax<qreal>(1.0, devicePixelRatioF());
    QImage img(qRound(sz.width() * dpr), qRound(sz.height() * dpr), QImage::Format_ARGB32_Premultiplied);
    img.setDevicePixelRatio(dpr);
    img.fill(Qt::transparent);
    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    svg.render(&painter, QRectF(QPointF(0, 0), QSizeF(sz)));
    return img;
}

QImage MdTextBrowser::cacheAndDecodeImage(const QString &key, const QUrl &resourceKey, const QByteArray &data,
                                          const QString &hintPath)
{
    if (data.isEmpty())
        return {};

    if (looksLikeSvg(data, hintPath)) {
        const QImage img = renderSvg(data);
        if (!img.isNull())
            m_rawSvgs.insert(key, data);
        return img;
    }

    // Detect animated GIF / WebP and play smoothly via QMovie
    {
        QBuffer probe;
        probe.setData(data);
        probe.open(QIODevice::ReadOnly);
        QImageReader reader(&probe);
        if (reader.supportsAnimation() && reader.imageCount() != 1) {
            AnimatedImage anim;
            anim.resourceKey = resourceKey;
            anim.buffer = new QBuffer(this);
            anim.buffer->setData(data);
            anim.buffer->open(QIODevice::ReadOnly);

            anim.movie = new QMovie(anim.buffer, QByteArray(), this);
            if (anim.movie->isValid() && anim.movie->frameCount() != 1 && anim.movie->jumpToFrame(0)) {
                const QImage first = anim.movie->currentImage();
                if (!first.isNull()) {
                    // Cache decoded RGBA frames only when estimated memory <= 32 MiB.
                    constexpr qint64 kMaxCacheBytes = 32LL * 1024 * 1024;
                    const int frames = anim.movie->frameCount();
                    const bool allowCache = (frames > 1) && (qint64(first.sizeInBytes()) * frames <= kMaxCacheBytes);
                    anim.movie->setCacheMode(allowCache ? QMovie::CacheAll : QMovie::CacheNone);

                    // Clean up any existing entry for the same key before replacing.
                    if (auto prev = m_movies.take(key); prev.movie || prev.buffer) {
                        if (prev.movie) {
                            prev.movie->stop();
                            delete prev.movie;
                        }
                        delete prev.buffer;
                    }

                    QMovie *moviePtr = anim.movie;
                    connect(moviePtr, &QMovie::frameChanged, this, [this, resourceKey, moviePtr]() {
                        if (!isVisible() || !m_hasActiveImages)
                            return;
                        const QImage frame = moviePtr->currentImage();
                        if (frame.isNull())
                            return;
                        document()->addResource(QTextDocument::ImageResource, resourceKey, scaleToFit(frame));
                        if (viewport())
                            viewport()->update();
                    });
                    if (isVisible() && m_hasActiveImages) {
                        anim.started = true;
                        moviePtr->start();
                    }
                    m_movies.insert(key, anim);
                    return scaleToFit(first);
                }
            }
            delete anim.movie;
            delete anim.buffer;
        }
    }

    QBuffer buf;
    buf.setData(data);
    buf.open(QIODevice::ReadOnly);
    QImageReader reader(&buf);
    reader.setAutoTransform(true);
    const QImage img = reader.read();
    if (!img.isNull()) {
        m_rawImages.insert(key, img);
        return scaleToFit(img);
    }
    return {};
}

QImage MdTextBrowser::scaleToFit(const QImage &src) const
{
    if (src.isNull())
        return src;
    const int maxW = maxImageWidth();
    const qreal dpr = src.devicePixelRatio();
    const int logicalW = qRound(src.width() / dpr);
    if (logicalW <= maxW)
        return src;
    QImage scaled = src.scaledToWidth(qRound(maxW * dpr), Qt::SmoothTransformation);
    scaled.setDevicePixelRatio(dpr);
    return scaled;
}

QImage MdTextBrowser::placeholderImage(const QString &label) const
{
    const QString text = label.isEmpty() ? QStringLiteral("[image]") : label;
    QFont f = font();
    f.setPointSize(9);
    const QFontMetrics fm(f);
    const QSize sz(qBound(80, fm.horizontalAdvance(text) + 20, 320), fm.height() + 12);
    QImage img(sz, QImage::Format_ARGB32_Premultiplied);
    img.fill(QColor(m_pal.codeBg));
    QPainter p(&img);
    p.setPen(QColor(m_pal.border));
    p.drawRect(0, 0, sz.width() - 1, sz.height() - 1);
    p.setFont(f);
    p.setPen(QColor(m_pal.muted));
    p.drawText(img.rect(), Qt::AlignCenter, fm.elidedText(text, Qt::ElideMiddle, sz.width() - 12));
    return img;
}

void MdTextBrowser::fetchRemoteImage(const QUrl &url, const QUrl &resourceKey)
{
    const QString key = resourceKey.toString();
    if (m_pendingUrls.contains(key) || m_failedUrls.contains(key))
        return;

    if (!m_nam)
        m_nam = new QNetworkAccessManager(this);

    m_pendingUrls.insert(key);
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("dc-mdview/1.0"));
    req.setTransferTimeout(kRemoteTimeoutMs);

    QNetworkReply *reply = m_nam->get(req);
    connect(reply, &QNetworkReply::downloadProgress, reply, [reply](qint64 received, qint64) {
        if (received > kMaxRemoteImageBytes)
            reply->abort();
    });
    const uint64_t gen = m_loadGeneration;
    connect(reply, &QNetworkReply::finished, this, [this, reply, resourceKey, key, gen]() {
        reply->deleteLater();
        if (gen != m_loadGeneration)
            return;
        m_pendingUrls.remove(key);

        if (reply->error() != QNetworkReply::NoError) {
            m_failedUrls.insert(key);
            return;
        }
        const QByteArray data = reply->readAll();
        if (data.size() > kMaxRemoteImageBytes) {
            m_failedUrls.insert(key);
            return;
        }

        const QImage rendered = cacheAndDecodeImage(key, resourceKey, data, reply->url().path());
        if (rendered.isNull()) {
            m_failedUrls.insert(key);
            return;
        }

        document()->addResource(QTextDocument::ImageResource, resourceKey, rendered);
        if (viewport() && viewport()->width() > 40)
            document()->setTextWidth(viewport()->width());
        document()->markContentsDirty(0, document()->characterCount());
        viewport()->update();
    });
}

QVariant MdTextBrowser::loadResource(int type, const QUrl &name)
{
    if (type != QTextDocument::ImageResource)
        return QTextBrowser::loadResource(type, name);

    const QString key = name.toString();
    if (auto animIt = m_movies.constFind(key); animIt != m_movies.constEnd() && animIt->movie)
        return scaleToFit(animIt->movie->currentImage());
    if (auto svgIt = m_rawSvgs.constFind(key); svgIt != m_rawSvgs.constEnd())
        return renderSvg(*svgIt);
    if (auto cached = m_rawImages.constFind(key); cached != m_rawImages.constEnd())
        return scaleToFit(*cached);

    // Handle data: URIs (e.g. embedded base64 PNG/GIF/SVG images)
    if (name.scheme().compare(QLatin1String("data"), Qt::CaseInsensitive) == 0) {
        const QString raw = name.toString();
        const qsizetype comma = raw.indexOf(u',');
        if (comma > 0) {
            const QString meta = raw.left(comma);
            QByteArray payload = raw.mid(comma + 1).toUtf8();
            if (meta.contains(QLatin1String(";base64"), Qt::CaseInsensitive))
                payload = QByteArray::fromBase64(payload);
            else
                payload = QUrl::fromPercentEncoding(payload).toUtf8();
            const QString hint = meta.contains(QLatin1String("svg"), Qt::CaseInsensitive) ? QStringLiteral(".svg")
                                                                                         : QString();
            const QImage img = cacheAndDecodeImage(key, name, payload, hint);
            if (!img.isNull())
                return img;
        }
        return placeholderImage(QStringLiteral("[invalid data image]"));
    }

    // Handle protocol-relative URLs (//example.com/img.png)
    QUrl effectiveUrl = name;
    if (key.startsWith(QLatin1String("//")))
        effectiveUrl = QUrl(QStringLiteral("https:") + key);

    if (isHttpUrl(effectiveUrl)) {
        if (!m_remoteImages)
            return placeholderImage(QStringLiteral("[remote image disabled]"));
        fetchRemoteImage(effectiveUrl, name);
        return placeholderImage(QStringLiteral("Loading image..."));
    }

    // Local file path (supports relative paths, file:// URLs, percent-encoding,
    // '+' in directory names like C++, and symlinked Markdown files).
    QStringList candidates;
    if (effectiveUrl.isLocalFile()) {
        candidates << effectiveUrl.toLocalFile();
    } else {
        QString rel = QUrl::fromPercentEncoding(effectiveUrl.path().toUtf8());
        if (rel.isEmpty())
            rel = QUrl::fromPercentEncoding(key.toUtf8());
        if (QFileInfo(rel).isAbsolute()) {
            candidates << rel;
        } else {
            if (!m_baseDir.isEmpty())
                candidates << QDir(m_baseDir).filePath(rel);
            if (!m_canonicalBaseDir.isEmpty() && m_canonicalBaseDir != m_baseDir)
                candidates << QDir(m_canonicalBaseDir).filePath(rel);
            candidates << rel;
        }
    }

    for (const QString &localPath : candidates) {
        QFile f(localPath);
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QImage img = cacheAndDecodeImage(key, name, f.readAll(), localPath);
        if (!img.isNull())
            return img;
    }

    const QString fallbackName = candidates.isEmpty() ? key : QFileInfo(candidates.first()).fileName();
    return placeholderImage(fallbackName);
}

void MdTextBrowser::rescaleCachedImages(bool force)
{
    if (m_rawImages.isEmpty() && m_rawSvgs.isEmpty() && m_movies.isEmpty())
        return;
    const int newW = maxImageWidth();
    if (!force && qAbs(newW - m_lastImageMaxW) < 12)
        return;
    m_lastImageMaxW = newW;

    for (auto it = m_rawImages.constBegin(); it != m_rawImages.constEnd(); ++it)
        document()->addResource(QTextDocument::ImageResource, QUrl(it.key()), scaleToFit(it.value()));
    for (auto it = m_rawSvgs.constBegin(); it != m_rawSvgs.constEnd(); ++it)
        document()->addResource(QTextDocument::ImageResource, QUrl(it.key()), renderSvg(it.value()));
    for (auto it = m_movies.constBegin(); it != m_movies.constEnd(); ++it) {
        if (it->movie) {
            const QImage frame = it->movie->currentImage();
            if (!frame.isNull())
                document()->addResource(QTextDocument::ImageResource, it->resourceKey, scaleToFit(frame));
        }
    }

    if (viewport() && viewport()->width() > 40)
        document()->setTextWidth(viewport()->width());
    document()->markContentsDirty(0, document()->characterCount());
    viewport()->update();
}

void MdTextBrowser::showEvent(QShowEvent *event)
{
    QTextBrowser::showEvent(event);
    if (m_hasActiveImages) {
        for (auto &anim : m_movies) {
            if (!anim.movie)
                continue;
            if (!anim.started) {
                anim.started = true;
                anim.movie->start();
            } else if (anim.movie->state() == QMovie::Paused) {
                anim.movie->setPaused(false);
            }
        }
    }
    QTimer::singleShot(0, this, [this]() {
        updateColumnMargins();
        rescaleCachedImages(true);
    });
}

void MdTextBrowser::hideEvent(QHideEvent *event)
{
    for (auto &anim : m_movies) {
        if (anim.movie && anim.movie->state() == QMovie::Running)
            anim.movie->setPaused(true);
    }
    QTextBrowser::hideEvent(event);
}

void MdTextBrowser::resizeEvent(QResizeEvent *event)
{
    QTextBrowser::resizeEvent(event);
    updateColumnMargins();
    rescaleCachedImages(false);
}

void MdTextBrowser::keyPressEvent(QKeyEvent *event)
{
    const Qt::KeyboardModifiers mods = event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    QScrollBar *sb = verticalScrollBar();
    if (mods == Qt::ControlModifier) {
        if (event->key() == Qt::Key_Home) {
            if (sb)
                sb->setValue(sb->minimum());
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_End) {
            if (sb)
                sb->setValue(sb->maximum());
            event->accept();
            return;
        }
    } else if (mods == Qt::NoModifier) {
        switch (event->key()) {
        case Qt::Key_PageDown:
            if (sb)
                sb->triggerAction(QAbstractSlider::SliderPageStepAdd);
            event->accept();
            return;
        case Qt::Key_PageUp:
            if (sb)
                sb->triggerAction(QAbstractSlider::SliderPageStepSub);
            event->accept();
            return;
        case Qt::Key_Space:
            if (sb) {
                const bool up = (event->modifiers() & Qt::ShiftModifier) != 0;
                sb->triggerAction(up ? QAbstractSlider::SliderPageStepSub : QAbstractSlider::SliderPageStepAdd);
            }
            event->accept();
            return;
        case Qt::Key_Down:
            if (sb)
                sb->setValue(sb->value() + qMax(36, fontMetrics().height() * 3));
            event->accept();
            return;
        case Qt::Key_Up:
            if (sb)
                sb->setValue(sb->value() - qMax(36, fontMetrics().height() * 3));
            event->accept();
            return;
        case Qt::Key_Home:
            if (sb)
                sb->setValue(sb->minimum());
            event->accept();
            return;
        case Qt::Key_End:
            if (sb)
                sb->setValue(sb->maximum());
            event->accept();
            return;
        case Qt::Key_Escape:
            event->ignore();
            return;
        default:
            break;
        }
    }
    QTextBrowser::keyPressEvent(event);
}

void MdTextBrowser::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier) {
        const int delta = event->angleDelta().y();
        if (delta != 0) {
            emit zoomStepRequested(delta > 0 ? 1 : -1);
            event->accept();
            return;
        }
    }
    QTextBrowser::wheelEvent(event);
}

void MdTextBrowser::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);

    const QString anchor = anchorAt(event->pos());
    if (!anchor.isEmpty()) {
        menu.addAction(tr("Open Link"), this, [this, anchor]() { emit linkActivated(QUrl(anchor)); });
        menu.addAction(tr("Copy Link Address"), this,
                       [anchor]() { QApplication::clipboard()->setText(anchor); });
        menu.addSeparator();
    }

    QAction *copyAct = menu.addAction(tr("Copy"), this, &QTextBrowser::copy);
    copyAct->setEnabled(textCursor().hasSelection());
    menu.addAction(tr("Select All"), this, &QTextBrowser::selectAll);
    menu.addSeparator();
    menu.addAction(tr("Copy Rendered HTML"), this, &MdTextBrowser::copyHtmlToClipboard);
    menu.addAction(tr("Copy Markdown Source"), this, &MdTextBrowser::copySourceRequested);
    menu.addSeparator();
    menu.addAction(tr("Toggle Raw Source"), this, &MdTextBrowser::toggleSourceRequested);
    menu.addAction(tr("Reload File"), this, &MdTextBrowser::reloadRequested);
    menu.addAction(tr("Open in Default Application"), this, &MdTextBrowser::openExternalRequested);

    menu.exec(event->globalPos());
}

void MdTextBrowser::copyHtmlToClipboard() const
{
    auto *mime = new QMimeData;
    mime->setHtml(document()->toHtml());
    mime->setText(document()->toPlainText());
    QApplication::clipboard()->setMimeData(mime);
}

void MdTextBrowser::updateLinkPreview(const QUrl &url)
{
    m_hoveredUrl = url;
    if (url.isEmpty()) {
        m_linkPreview->setVisible(false);
        return;
    }
    const QString text = url.toString();
    m_linkPreview->setText(fontMetrics().elidedText(text, Qt::ElideMiddle, qMax(120, width() - 40)));
    m_linkPreview->adjustSize();
    repositionLinkPreview();
    m_linkPreview->setVisible(true);
    m_linkPreview->raise();
}

void MdTextBrowser::repositionLinkPreview()
{
    if (!m_linkPreview)
        return;
    const int sbH = horizontalScrollBar() && horizontalScrollBar()->isVisible() ? horizontalScrollBar()->height() : 0;
    const int y = height() - m_linkPreview->height() - sbH - 6;
    m_linkPreview->move(8, qMax(4, y));
}
