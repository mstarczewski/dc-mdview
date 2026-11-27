#pragma once

#include "MarkdownRenderer.h"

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

    void setBaseDir(const QString &dir);
    void setPaletteColors(const MdPalette &pal);
    void setLimitWidth(bool limit);
    void setRemoteImagesEnabled(bool enabled);
    void setZoomPercent(int percent);
    void clearImageCaches();

    void setMarkdownHtml(const QString &html, const RenderOptions &opt);
    void rescaleCachedImages();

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
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    void updateViewportColumn();
    int maxImageWidth() const;
    QImage decodeImageData(const QByteArray &data, const QString &hintPath) const;
    QImage scaleToFit(const QImage &src) const;
    QImage placeholderImage(const QString &label) const;
    void fetchRemoteImage(const QUrl &url, const QUrl &resourceKey);
    void updateLinkPreview(const QUrl &url);
    void repositionLinkPreview();

    QString m_baseDir;
    MdPalette m_pal = MdPalette::lightPalette();
    bool m_limitWidth = true;
    bool m_remoteImages = true;
    int m_zoom = 100;
    int m_lastImageMaxW = 0;

    // Raw unscaled images keyed by resource URL string so window resizes can
    // rescale without re-reading disk or network.
    QHash<QString, QImage> m_rawImages;
    QSet<QString> m_pendingUrls;
    QSet<QString> m_failedUrls;

    QNetworkAccessManager *m_nam = nullptr; // lazily created
    QLabel *m_linkPreview = nullptr;
    QUrl m_hoveredUrl;
};
