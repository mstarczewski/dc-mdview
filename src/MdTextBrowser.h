#pragma once

#include "MarkdownRenderer.h"

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QSet>
#include <QTextBrowser>
#include <QUrl>

class QBuffer;
class QLabel;
class QMovie;
class QNetworkAccessManager;

class MdTextBrowser final : public QTextBrowser
{
    Q_OBJECT

public:
    explicit MdTextBrowser(QWidget *parent = nullptr);
    ~MdTextBrowser() override;

    void setBaseDir(const QString &dir, const QString &canonicalDir = QString());
    void setPaletteColors(const MdPalette &pal);
    void setLimitWidth(bool limit);
    void setRemoteImagesEnabled(bool enabled);
    void setZoomPercent(int percent);
    void clearImageCaches();

    void setMarkdownHtml(const QString &html, const RenderOptions &opt,
                         const QHash<QString, QImage> &mathImages = {});
    void rescaleCachedImages(bool force = false);

    void copyHtmlToClipboard() const;

signals:
    void linkActivated(const QUrl &url);
    void zoomStepRequested(int deltaSteps);
    void openExternalRequested();
    void copySourceRequested();
    void toggleSourceRequested();
    void reloadRequested();

protected:
    QVariant loadResource(int type, const QUrl &name) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    struct AnimatedImage {
        QUrl resourceKey;
        QBuffer *buffer = nullptr;
        QMovie *movie = nullptr;
        bool started = false;
    };

    void updateColumnMargins();
    int effectiveColumnWidth() const;
    int maxImageWidth() const;
    QImage renderSvg(const QByteArray &svgData) const;
    QImage cacheAndDecodeImage(const QString &key, const QUrl &resourceKey, const QByteArray &data,
                               const QString &hintPath);
    QImage scaleToFit(const QImage &src) const;
    QImage placeholderImage(const QString &label) const;
    void fetchRemoteImage(const QUrl &url, const QUrl &resourceKey);
    void updateLinkPreview(const QUrl &url);
    void repositionLinkPreview();

    QString m_baseDir;
    QString m_canonicalBaseDir;
    MdPalette m_pal = MdPalette::lightPalette();
    bool m_limitWidth = true;
    bool m_remoteImages = true;
    int m_zoom = 100;
    int m_lastImageMaxW = 0;
    uint64_t m_loadGeneration = 0;
    bool m_hasActiveImages = false;

    // Raw unscaled images, raw SVG sources, and active QMovie animations keyed by
    // resource URL string so resizes/show() stay crisp and animations run smoothly.
    QHash<QString, QImage> m_rawImages;
    QHash<QString, QByteArray> m_rawSvgs;
    QHash<QString, AnimatedImage> m_movies;
    QSet<QString> m_pendingUrls;
    QSet<QString> m_failedUrls;

    QNetworkAccessManager *m_nam = nullptr; // lazily created
    QLabel *m_linkPreview = nullptr;
    QUrl m_hoveredUrl;
};
