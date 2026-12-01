#pragma once

#include "MarkdownRenderer.h"

#include <QByteArray>
#include <QList>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QWidget>

class MdTextBrowser;
class QCheckBox;
class QFileSystemWatcher;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QSplitter;
class QTimer;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

class MdViewerWidget final : public QWidget
{
    Q_OBJECT

public:
    explicit MdViewerWidget(QWidget *parent = nullptr);
    ~MdViewerWidget() override;

    bool loadFile(const QString &path, int showFlags = 0);
    void applyShowFlags(int showFlags);

    // Double Commander WLX commands
    void copySelection();
    void selectAll();
    void setScrollPercent(int percent);
    bool searchText(const QString &query, int wlxFlags);
    bool printDocument();

    // Testing / inspection helpers
    void setThemeOverride(int themeMode);
    void setTocVisible(bool visible);
    void setSourceMode(bool raw);
    MdTextBrowser *browser() const { return m_browser; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct HistoryEntry {
        QString filePath;
        QString anchor;
        int scrollY = 0;
    };

    void setupUi();
    void setupShortcuts();
    void applyThemeChrome();
    bool isDarkActive() const;
    RenderOptions currentRenderOptions() const;

    bool openPathInternal(const QString &path, const QString &anchor, bool recordHistory, int restoreScrollY = -1);
    void rerender(bool preserveScroll);
    void populateToc(const QList<TocEntry> &toc);
    void updateActiveTocItem();
    void updateNavButtons();
    void updateStatsLabel();
    void updateZoomLabel();
    void watchCurrentFile();

    void navigateBack();
    void navigateForward();
    void handleLink(const QUrl &url);
    void adjustZoom(int deltaSteps);
    void resetZoom();
    void cycleTheme();
    void toggleToc();
    void toggleSource();
    void toggleWidth();
    void toggleRemoteImages();
    void reloadCurrentFile();

    void openFindBar();
    void closeFindBar();
    void handleEscape();
    bool isStandaloneViewerWindow() const;
    void attachStandaloneWindowFilter();
    bool handleViewerKeyEvent(QKeyEvent *ke, bool fromOuterWindow);
    void runFindBarSearch(bool backwards, bool fromStart);
    void highlightAllMatches(const QString &query, bool matchCase, bool wholeWords);

    QString m_filePath;
    QByteArray m_rawUtf8;
    bool m_sourceMode = false;
    bool m_dcDarkHint = false;
    bool m_hasDcDarkHint = false;
    double m_lastRenderedDpr = 1.0;
    bool m_hasMathFormulas = false;
    QList<TocEntry> m_toc;
    QList<QTreeWidgetItem *> m_tocItems;

    QList<HistoryEntry> m_history;
    int m_historyIndex = -1;

    // UI elements
    QFrame *m_toolbar = nullptr;
    QToolButton *m_btnBack = nullptr;
    QToolButton *m_btnFwd = nullptr;
    QToolButton *m_btnToc = nullptr;
    QToolButton *m_btnSource = nullptr;
    QToolButton *m_btnTheme = nullptr;
    QToolButton *m_btnWidth = nullptr;
    QToolButton *m_btnRemote = nullptr;
    QToolButton *m_btnZoomOut = nullptr;
    QToolButton *m_btnZoomReset = nullptr;
    QToolButton *m_btnZoomIn = nullptr;
    QToolButton *m_btnFind = nullptr;
    QToolButton *m_btnPrint = nullptr;
    QToolButton *m_btnReload = nullptr;
    QLabel *m_statsLabel = nullptr;

    QSplitter *m_splitter = nullptr;
    QTreeWidget *m_tocTree = nullptr;
    MdTextBrowser *m_browser = nullptr;

    // Inline search bar
    QFrame *m_findBar = nullptr;
    QLineEdit *m_findEdit = nullptr;
    QLabel *m_findCount = nullptr;
    QToolButton *m_findCase = nullptr;
    QToolButton *m_findWord = nullptr;

    // Auto-reload watcher
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer *m_reloadTimer = nullptr;

    // Last search state for WLX ListSearchText
    QString m_lastWlxQuery;
    QPointer<QWidget> m_watchedTopWindow;
};
