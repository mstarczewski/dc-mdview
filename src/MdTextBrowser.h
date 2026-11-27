#pragma once

#include "MarkdownRenderer.h"

#include <QByteArray>
#include <QHash>
#include <QImage>
#include <QSet>
#include <QTextBrowser>
#include <QUrl>

class QLabel;
class QNetworkAccessManager;

class MdTextBrowser final : public QTextBrowser
{
    Q_OBJECT

public:
    explicit MdTextBrowser(QWidget *parent = nullptr);

    void setBaseDir(const QString &dir, const QString &canonicalDir = QString());
    void setPaletteColors(const MdPalette &pal);
    void setLimitWidth(bool limit);
    void setRemoteImagesEnabled(bool enabled);
    void setZoomPercent(int percent);
    void clearImageCaches();

    void setMarkdownHtml(const QString &html, const RenderOptions &opt);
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
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void updateColumnMargins();
    int effectiveColumnWidth() const;
    int maxImageWidth() const;
    QImage renderSvg(const QByteArray &svgData) const;
    QImage decodeRasterImage(const QByteArray &data) const;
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

    // Raw unscaled images and raw SVG sources keyed by resource URL string so
    // window resizes and initial show() always produce crisp, properly sized images.
    QHash<QString, QImage> m_rawImages;
    QHash<QString, QByteArray> m_rawSvgs;
    QSet<QString> m_pendingUrls;
    QSet<QString> m_failedUrls;

    QNetworkAccessManager *m_nam = nullptr; // lazily created
    QLabel *m_linkPreview = nullptr;
    QUrl m_hoveredUrl;
};
