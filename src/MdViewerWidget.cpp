#include "MdViewerWidget.h"

#include "MdTextBrowser.h"
#include "Settings.h"
#include "wlxplugin.h"

#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPointer>
#include <QPrintDialog>
#include <QPrinter>
#include <QRegularExpression>
#include <QScrollBar>
#include <QShortcut>
#include <QSplitter>
#include <QStringDecoder>
#include <QTextBlock>
#include <QTextDocument>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

constexpr int kZoomStep = 10;

QByteArray decodeFileToUtf8(const QByteArray &raw)
{
    // Strip UTF-8 BOM
    if (raw.size() >= 3 && uchar(raw[0]) == 0xEF && uchar(raw[1]) == 0xBB && uchar(raw[2]) == 0xBF)
        return raw.mid(3);

    // UTF-16 LE/BE BOM
    if (raw.size() >= 2 && uchar(raw[0]) == 0xFF && uchar(raw[1]) == 0xFE) {
        QStringDecoder dec(QStringDecoder::Utf16LE);
        const QString s = dec.decode(raw.mid(2));
        return s.toUtf8();
    }
    if (raw.size() >= 2 && uchar(raw[0]) == 0xFE && uchar(raw[1]) == 0xFF) {
        QStringDecoder dec(QStringDecoder::Utf16BE);
        const QString s = dec.decode(raw.mid(2));
        return s.toUtf8();
    }

    // Validate UTF-8; fall back to system/Latin-1 only if invalid bytes appear.
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString decoded = utf8.decode(raw);
    if (!utf8.hasError())
        return raw;
    return QString::fromLatin1(raw).toUtf8();
}

bool isMarkdownExtension(const QString &path)
{
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QLatin1String("md") || ext == QLatin1String("markdown") || ext == QLatin1String("mdown") ||
           ext == QLatin1String("mkd") || ext == QLatin1String("mkdn") || ext == QLatin1String("mdwn") ||
           ext == QLatin1String("mdtxt") || ext == QLatin1String("rmd") || ext == QLatin1String("qmd");
}

QToolButton *makeToolBtn(const QString &text, const QString &tip, bool checkable = false, QWidget *parent = nullptr)
{
    auto *b = new QToolButton(parent);
    b->setText(text);
    b->setToolTip(tip);
    b->setCheckable(checkable);
    b->setAutoRaise(true);
    b->setFocusPolicy(Qt::NoFocus);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

} // namespace

MdViewerWidget::MdViewerWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setupUi();
    setupShortcuts();

    m_watcher = new QFileSystemWatcher(this);
    m_reloadTimer = new QTimer(this);
    m_reloadTimer->setSingleShot(true);
    m_reloadTimer->setInterval(120);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, [this]() { m_reloadTimer->start(); });
    connect(m_reloadTimer, &QTimer::timeout, this, &MdViewerWidget::reloadCurrentFile);

    if (parent) {
        parent->installEventFilter(this);
        setGeometry(parent->rect());
    }

    applyThemeChrome();
}

MdViewerWidget::~MdViewerWidget()
{
    if (m_watchedTopWindow)
        m_watchedTopWindow->removeEventFilter(this);
    if (parentWidget())
        parentWidget()->removeEventFilter(this);
}

void MdViewerWidget::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // -------------------------------------------------------- compact toolbar
    m_toolbar = new QFrame(this);
    m_toolbar->setFixedHeight(30);
    auto *tb = new QHBoxLayout(m_toolbar);
    tb->setContentsMargins(6, 2, 8, 2);
    tb->setSpacing(2);

    m_btnBack = makeToolBtn(QStringLiteral("\u2190"), tr("Back (Alt+Left)"), false, m_toolbar);
    m_btnFwd = makeToolBtn(QStringLiteral("\u2192"), tr("Forward (Alt+Right)"), false, m_toolbar);
    m_btnBack->setEnabled(false);
    m_btnFwd->setEnabled(false);

    m_btnToc = makeToolBtn(QStringLiteral("\u2630 TOC"), tr("Toggle Table of Contents (Ctrl+T)"), true, m_toolbar);
    m_btnSource = makeToolBtn(QStringLiteral("Source"), tr("Toggle Raw Markdown Source (Ctrl+U)"), true, m_toolbar);
    m_btnTheme = makeToolBtn(QString(), tr("Switch Theme: Auto / Light / Dark"), false, m_toolbar);
    m_btnWidth = makeToolBtn(QStringLiteral("Column"), tr("Toggle Reading Column vs Full Width"), true, m_toolbar);
    m_btnRemote = makeToolBtn(QStringLiteral("Web Img"), tr("Load Remote HTTP(S) Images"), true, m_toolbar);

    m_btnZoomOut = makeToolBtn(QStringLiteral("\u2212"), tr("Zoom Out (Ctrl+-)"), false, m_toolbar);
    m_btnZoomReset = makeToolBtn(QStringLiteral("100%"), tr("Reset Zoom (Ctrl+0)"), false, m_toolbar);
    m_btnZoomIn = makeToolBtn(QStringLiteral("+"), tr("Zoom In (Ctrl++)"), false, m_toolbar);

    m_btnFind = makeToolBtn(QStringLiteral("Find"), tr("Find in Document (Ctrl+F)"), false, m_toolbar);
    m_btnPrint = makeToolBtn(QStringLiteral("Print"), tr("Print / Export PDF (Ctrl+P)"), false, m_toolbar);
    m_btnReload = makeToolBtn(QStringLiteral("\u21BB"), tr("Reload File (F5)"), false, m_toolbar);

    m_statsLabel = new QLabel(m_toolbar);
    m_statsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    auto addSep = [this, tb]() {
        auto *s = new QFrame(m_toolbar);
        s->setFrameShape(QFrame::VLine);
        s->setFixedHeight(16);
        tb->addWidget(s);
    };

    tb->addWidget(m_btnBack);
    tb->addWidget(m_btnFwd);
    addSep();
    tb->addWidget(m_btnToc);
    tb->addWidget(m_btnSource);
    tb->addWidget(m_btnTheme);
    tb->addWidget(m_btnWidth);
    tb->addWidget(m_btnRemote);
    addSep();
    tb->addWidget(m_btnZoomOut);
    tb->addWidget(m_btnZoomReset);
    tb->addWidget(m_btnZoomIn);
    addSep();
    tb->addWidget(m_btnFind);
    tb->addWidget(m_btnPrint);
    tb->addWidget(m_btnReload);
    tb->addStretch(1);
    tb->addWidget(m_statsLabel);

    root->addWidget(m_toolbar);

    // --------------------------------------------------- TOC + browser split
    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setHandleWidth(1);
    m_splitter->setChildrenCollapsible(true);

    m_tocTree = new QTreeWidget(m_splitter);
    m_tocTree->setHeaderHidden(true);
    m_tocTree->setFrameShape(QFrame::NoFrame);
    m_tocTree->setIndentation(14);
    m_tocTree->setRootIsDecorated(true);
    m_tocTree->setFocusPolicy(Qt::ClickFocus);
    m_tocTree->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_tocTree->setTextElideMode(Qt::ElideRight);

    m_browser = new MdTextBrowser(m_splitter);

    m_splitter->addWidget(m_tocTree);
    m_splitter->addWidget(m_browser);
    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);

    const MdSettings &st = MdSettings::get();
    m_btnToc->setChecked(st.toc);
    m_btnWidth->setChecked(st.limitWidth);
    m_btnRemote->setChecked(st.remoteImages);
    m_browser->setLimitWidth(st.limitWidth);
    m_browser->setRemoteImagesEnabled(st.remoteImages);
    m_browser->setZoomPercent(st.zoom);
    m_tocTree->setVisible(st.toc);
    m_splitter->setSizes({st.toc ? st.tocWidth : 0, 800});
    updateZoomLabel();

    root->addWidget(m_splitter, 1);

    // ------------------------------------------------------ inline find bar
    m_findBar = new QFrame(this);
    m_findBar->setFixedHeight(34);
    m_findBar->setVisible(false);
    auto *fb = new QHBoxLayout(m_findBar);
    fb->setContentsMargins(8, 3, 8, 3);
    fb->setSpacing(4);

    m_findEdit = new QLineEdit(m_findBar);
    m_findEdit->setPlaceholderText(tr("Find in document..."));
    m_findEdit->setClearButtonEnabled(true);

    m_findCount = new QLabel(m_findBar);
    m_findCount->setMinimumWidth(64);
    m_findCount->setAlignment(Qt::AlignCenter);

    auto *btnPrev = makeToolBtn(QStringLiteral("\u25B2"), tr("Previous match (Shift+Enter)"), false, m_findBar);
    auto *btnNext = makeToolBtn(QStringLiteral("\u25BC"), tr("Next match (Enter)"), false, m_findBar);
    m_findCase = makeToolBtn(QStringLiteral("Aa"), tr("Match case"), true, m_findBar);
    m_findWord = makeToolBtn(QStringLiteral("W"), tr("Whole words"), true, m_findBar);
    auto *btnClose = makeToolBtn(QStringLiteral("\u2715"), tr("Close search (Esc)"), false, m_findBar);

    fb->addWidget(m_findEdit, 1);
    fb->addWidget(m_findCount);
    fb->addWidget(btnPrev);
    fb->addWidget(btnNext);
    fb->addWidget(m_findCase);
    fb->addWidget(m_findWord);
    fb->addWidget(btnClose);

    root->addWidget(m_findBar);

    // --------------------------------------------------------------- signals
    connect(m_btnBack, &QToolButton::clicked, this, &MdViewerWidget::navigateBack);
    connect(m_btnFwd, &QToolButton::clicked, this, &MdViewerWidget::navigateForward);
    connect(m_btnToc, &QToolButton::clicked, this, &MdViewerWidget::toggleToc);
    connect(m_btnSource, &QToolButton::clicked, this, &MdViewerWidget::toggleSource);
    connect(m_btnTheme, &QToolButton::clicked, this, &MdViewerWidget::cycleTheme);
    connect(m_btnWidth, &QToolButton::clicked, this, &MdViewerWidget::toggleWidth);
    connect(m_btnRemote, &QToolButton::clicked, this, &MdViewerWidget::toggleRemoteImages);
    connect(m_btnZoomOut, &QToolButton::clicked, this, [this]() { adjustZoom(-1); });
    connect(m_btnZoomReset, &QToolButton::clicked, this, &MdViewerWidget::resetZoom);
    connect(m_btnZoomIn, &QToolButton::clicked, this, [this]() { adjustZoom(1); });
    connect(m_btnFind, &QToolButton::clicked, this, &MdViewerWidget::openFindBar);
    connect(m_btnPrint, &QToolButton::clicked, this, &MdViewerWidget::printDocument);
    connect(m_btnReload, &QToolButton::clicked, this, &MdViewerWidget::reloadCurrentFile);

    connect(m_browser, &MdTextBrowser::linkActivated, this, &MdViewerWidget::handleLink);
    connect(m_browser, &MdTextBrowser::zoomStepRequested, this, &MdViewerWidget::adjustZoom);
    connect(m_browser, &MdTextBrowser::toggleSourceRequested, this, &MdViewerWidget::toggleSource);
    connect(m_browser, &MdTextBrowser::reloadRequested, this, &MdViewerWidget::reloadCurrentFile);
    connect(m_browser, &MdTextBrowser::copySourceRequested, this, [this]() {
        QApplication::clipboard()->setText(QString::fromUtf8(m_rawUtf8));
    });
    connect(m_browser, &MdTextBrowser::openExternalRequested, this, [this]() {
        if (!m_filePath.isEmpty())
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_filePath));
    });
    connect(m_browser->verticalScrollBar(), &QScrollBar::valueChanged, this, &MdViewerWidget::updateActiveTocItem);

    connect(m_tocTree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) {
        if (!item)
            return;
        const QString anchor = item->data(0, Qt::UserRole).toString();
        if (!anchor.isEmpty())
            m_browser->scrollToAnchor(anchor);
        m_browser->setFocus();
    });

    connect(m_splitter, &QSplitter::splitterMoved, this, [this]() {
        if (m_tocTree->isVisible()) {
            const int w = m_tocTree->width();
            if (w >= 80) {
                auto &s = MdSettings::get();
                s.tocWidth = w;
                s.save();
            }
        }
    });

    connect(m_findEdit, &QLineEdit::textChanged, this, [this]() { runFindBarSearch(false, true); });
    connect(m_findEdit, &QLineEdit::returnPressed, this, [this]() {
        const bool back = (QApplication::keyboardModifiers() & Qt::ShiftModifier) != 0;
        runFindBarSearch(back, false);
    });
    connect(btnNext, &QToolButton::clicked, this, [this]() { runFindBarSearch(false, false); });
    connect(btnPrev, &QToolButton::clicked, this, [this]() { runFindBarSearch(true, false); });
    connect(m_findCase, &QToolButton::toggled, this, [this]() { runFindBarSearch(false, true); });
    connect(m_findWord, &QToolButton::toggled, this, [this]() { runFindBarSearch(false, true); });
    connect(btnClose, &QToolButton::clicked, this, &MdViewerWidget::closeFindBar);

    m_findEdit->installEventFilter(this);
    m_browser->installEventFilter(this);
    m_tocTree->installEventFilter(this);
}

void MdViewerWidget::setupShortcuts()
{
    auto bind = [this](const QKeySequence &seq, auto slot) {
        auto *sc = new QShortcut(seq, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, this, slot);
    };
    bind(QKeySequence::Find, &MdViewerWidget::openFindBar);
    bind(QKeySequence(Qt::CTRL | Qt::Key_T), &MdViewerWidget::toggleToc);
    bind(QKeySequence(Qt::CTRL | Qt::Key_U), &MdViewerWidget::toggleSource);
    bind(QKeySequence(Qt::CTRL | Qt::Key_Plus), [this]() { adjustZoom(1); });
    bind(QKeySequence(Qt::CTRL | Qt::Key_Equal), [this]() { adjustZoom(1); });
    bind(QKeySequence(Qt::CTRL | Qt::Key_Minus), [this]() { adjustZoom(-1); });
    bind(QKeySequence(Qt::CTRL | Qt::Key_0), &MdViewerWidget::resetZoom);
    bind(QKeySequence(Qt::CTRL | Qt::Key_P), &MdViewerWidget::printDocument);
    bind(QKeySequence(Qt::Key_F5), &MdViewerWidget::reloadCurrentFile);
    bind(QKeySequence(Qt::ALT | Qt::Key_Left), &MdViewerWidget::navigateBack);
    bind(QKeySequence(Qt::ALT | Qt::Key_Right), &MdViewerWidget::navigateForward);
    bind(QKeySequence(Qt::Key_Escape), &MdViewerWidget::handleEscape);
}

bool MdViewerWidget::isStandaloneViewerWindow() const
{
    const QWidget *top = window();
    if (!top || top == this)
        return false;

    const QString obj = top->objectName();
    if (obj.compare(QLatin1String("frmMain"), Qt::CaseInsensitive) == 0)
        return false;
    if (obj.compare(QLatin1String("frmViewer"), Qt::CaseInsensitive) == 0)
        return true;

    // Never treat Double Commander's main window (Ctrl+Q QuickView) as standalone
    if (top->windowTitle().startsWith(QLatin1String("Double Commander"), Qt::CaseInsensitive))
        return false;

    // In QuickView (Ctrl+Q), the viewer occupies only one file panel (~50% width).
    // In F3 Lister, the viewer spans nearly the entire window width.
    const int refW = parentWidget() ? parentWidget()->width() : width();
    return top->width() > 0 && refW >= top->width() - 40;
}

void MdViewerWidget::handleEscape()
{
    if (m_findBar->isVisible()) {
        closeFindBar();
        return;
    }

    if (isStandaloneViewerWindow()) {
        QPointer<QWidget> top(window());
        QTimer::singleShot(0, top, [top]() {
            if (top)
                top->close();
        });
    }
}

bool MdViewerWidget::isDarkActive() const
{
    const int mode = MdSettings::get().theme;
    if (mode == MdSettings::Dark)
        return true;
    if (mode == MdSettings::Light)
        return false;
    if (m_hasDcDarkHint)
        return m_dcDarkHint;
    const QColor winBg = palette().color(QPalette::Window);
    return winBg.lightness() < 128;
}

RenderOptions MdViewerWidget::currentRenderOptions() const
{
    RenderOptions opt;
    opt.pal = isDarkActive() ? MdPalette::darkPalette() : MdPalette::lightPalette();
    const double sysPt = qMax(9.0, QApplication::font().pointSizeF());
    opt.basePt = sysPt * (MdSettings::get().zoom / 100.0);
    opt.dpr = m_browser ? m_browser->devicePixelRatioF() : devicePixelRatioF();
    opt.bodyFamily = QApplication::font().family();
    opt.monoFamily = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    return opt;
}

void MdViewerWidget::applyThemeChrome()
{
    const MdPalette pal = isDarkActive() ? MdPalette::darkPalette() : MdPalette::lightPalette();
    m_browser->setPaletteColors(pal);

    QPalette qp = palette();
    qp.setColor(QPalette::Window, QColor(pal.bg));
    qp.setColor(QPalette::Base, QColor(pal.codeBg));
    qp.setColor(QPalette::WindowText, QColor(pal.fg));
    qp.setColor(QPalette::Text, QColor(pal.fg));
    setPalette(qp);
    m_tocTree->setPalette(qp);

    const QString hoverBg = pal.dark ? QStringLiteral("#262c36") : QStringLiteral("#eaeef2");
    const QString checkedBg = pal.dark ? QStringLiteral("#1f3a5f") : QStringLiteral("#ddf4ff");

    const QString barStyle = QStringLiteral(
        "QFrame { background-color: %1; border-bottom: 1px solid %2; color: %3; }"
        "QFrame[frameShape=\"5\"] { background-color: %2; border: none; max-width: 1px; }"
        "QToolButton { color: %3; background: transparent; border: 1px solid transparent; "
        "  border-radius: 4px; padding: 2px 6px; font-size: 11px; }"
        "QToolButton:hover { background-color: %4; }"
        "QToolButton:checked { background-color: %5; border-color: %6; color: %6; }"
        "QToolButton:disabled { color: %7; }"
        "QLabel { color: %7; border: none; font-size: 11px; }")
                                 .arg(pal.codeBg, pal.border, pal.fg, hoverBg, checkedBg, pal.link, pal.muted);
    m_toolbar->setStyleSheet(barStyle);

    m_findBar->setStyleSheet(
        QStringLiteral(
            "QFrame { background-color: %1; border-top: 1px solid %2; color: %3; }"
            "QLineEdit { background-color: %4; color: %3; border: 1px solid %2; border-radius: 4px; padding: 2px 6px; }"
            "QLineEdit:focus { border-color: %6; }"
            "QToolButton { color: %3; background: transparent; border: 1px solid transparent; "
            "  border-radius: 4px; padding: 2px 6px; font-size: 11px; }"
            "QToolButton:hover { background-color: %5; }"
            "QToolButton:checked { background-color: %7; border-color: %6; color: %6; }"
            "QLabel { color: %8; border: none; font-size: 11px; }")
            .arg(pal.codeBg, pal.border, pal.fg, pal.bg, hoverBg, pal.link, checkedBg, pal.muted));

    m_tocTree->setStyleSheet(
        QStringLiteral("QTreeWidget { background-color: %1; color: %2; border: none; padding: 6px 4px; font-size: 12px; }"
                       "QTreeWidget::item { padding: 3px 4px; border-radius: 3px; }"
                       "QTreeWidget::item:hover { background-color: %3; }"
                       "QTreeWidget::item:selected { background-color: %4; color: %5; font-weight: 600; }")
            .arg(pal.codeBg, pal.fg, hoverBg, checkedBg, pal.link));

    m_splitter->setStyleSheet(QStringLiteral("QSplitter::handle { background-color: %1; }").arg(pal.border));

    const int mode = MdSettings::get().theme;
    if (mode == MdSettings::Auto)
        m_btnTheme->setText(QStringLiteral("Theme: Auto"));
    else if (mode == MdSettings::Light)
        m_btnTheme->setText(QStringLiteral("Theme: Light"));
    else
        m_btnTheme->setText(QStringLiteral("Theme: Dark"));
}

bool MdViewerWidget::loadFile(const QString &path, int showFlags)
{
    applyShowFlags(showFlags);
    m_history.clear();
    m_historyIndex = -1;
    const bool ok = openPathInternal(path, QString(), true);
    if (ok) {
        // In standalone F3 viewer, focus the document so keyboard scrolling and
        // Esc work immediately; in Ctrl+Q QuickView, leave focus on DC's file panel.
        QTimer::singleShot(0, this, [this]() {
            if (isStandaloneViewerWindow() && !m_findBar->isVisible())
                m_browser->setFocus();
        });
    }
    return ok;
}

void MdViewerWidget::applyShowFlags(int showFlags)
{
    if (showFlags & (lcp_darkmode | lcp_darkmodenative)) {
        m_hasDcDarkHint = true;
        m_dcDarkHint = true;
    } else if (showFlags != 0) {
        m_hasDcDarkHint = false;
    }
    applyThemeChrome();
}

bool MdViewerWidget::openPathInternal(const QString &path, const QString &anchor, bool recordHistory,
                                      int restoreScrollY)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return false;

    const QByteArray raw = f.readAll();
    const QString canonical = QFileInfo(path).absoluteFilePath();

    if (recordHistory) {
        // Save current scroll position in current history entry before moving
        if (m_historyIndex >= 0 && m_historyIndex < m_history.size())
            m_history[m_historyIndex].scrollY = m_browser->verticalScrollBar()->value();
        while (m_history.size() > m_historyIndex + 1)
            m_history.removeLast();
        m_history.append({canonical, anchor, 0});
        m_historyIndex = m_history.size() - 1;
    }

    m_filePath = canonical;
    m_rawUtf8 = decodeFileToUtf8(raw);
    m_browser->clearImageCaches();
    m_browser->setBaseDir(QFileInfo(canonical).absolutePath(), QFileInfo(canonical).canonicalPath());
    watchCurrentFile();

    rerender(false);
    updateStatsLabel();
    updateNavButtons();

    if (!anchor.isEmpty())
        m_browser->scrollToAnchor(anchor);
    else if (restoreScrollY >= 0)
        m_browser->verticalScrollBar()->setValue(restoreScrollY);
    else
        m_browser->verticalScrollBar()->setValue(0);

    return true;
}

void MdViewerWidget::rerender(bool preserveScroll)
{
    const int oldScroll = preserveScroll ? m_browser->verticalScrollBar()->value() : 0;
    const RenderOptions opt = currentRenderOptions();
    m_lastRenderedDpr = opt.dpr;
    const RenderResult res =
        m_sourceMode ? MarkdownRenderer::renderSource(m_rawUtf8, opt) : MarkdownRenderer::render(m_rawUtf8, opt);
    m_hasMathFormulas = !res.mathImages.isEmpty();

    m_browser->setMarkdownHtml(res.html, opt, res.mathImages);
    if (!m_sourceMode)
        populateToc(res.toc);

    if (preserveScroll)
        m_browser->verticalScrollBar()->setValue(oldScroll);

    if (m_findBar->isVisible() && !m_findEdit->text().isEmpty())
        runFindBarSearch(false, true);
}

void MdViewerWidget::populateToc(const QList<TocEntry> &toc)
{
    m_toc = toc;
    m_tocItems.clear();
    m_tocTree->clear();

    QList<QPair<int, QTreeWidgetItem *>> stack;
    for (const TocEntry &e : toc) {
        while (!stack.isEmpty() && stack.last().first >= e.level)
            stack.removeLast();

        auto *item = new QTreeWidgetItem;
        item->setText(0, e.text);
        item->setToolTip(0, e.text);
        item->setData(0, Qt::UserRole, e.anchor);
        if (stack.isEmpty())
            m_tocTree->addTopLevelItem(item);
        else
            stack.last().second->addChild(item);

        stack.append({e.level, item});
        m_tocItems.append(item);
    }
    m_tocTree->expandAll();

    // Auto-hide TOC panel if document has no headings, while keeping button state
    const bool wantToc = MdSettings::get().toc && !toc.isEmpty() && width() >= 420;
    m_tocTree->setVisible(wantToc);
}

void MdViewerWidget::updateActiveTocItem()
{
    if (!m_tocTree->isVisible() || m_tocItems.isEmpty())
        return;

    QTextDocument *doc = m_browser->document();
    QAbstractTextDocumentLayout *layout = doc ? doc->documentLayout() : nullptr;
    if (!layout)
        return;

    const qreal scrollY = m_browser->verticalScrollBar()->value() + 28.0;
    QString activeAnchor;
    for (QTextBlock b = doc->begin(); b.isValid(); b = b.next()) {
        for (auto it = b.begin(); !it.atEnd(); ++it) {
            const QStringList names = it.fragment().charFormat().anchorNames();
            if (names.isEmpty())
                continue;
            for (const QString &n : names) {
                if (n.startsWith(QLatin1String("fn")))
                    continue;
                const qreal y = layout->blockBoundingRect(b).top();
                if (y <= scrollY || activeAnchor.isEmpty())
                    activeAnchor = n;
                break;
            }
        }
    }
    if (activeAnchor.isEmpty())
        return;

    for (QTreeWidgetItem *item : m_tocItems) {
        if (item->data(0, Qt::UserRole).toString() == activeAnchor) {
            if (m_tocTree->currentItem() != item) {
                m_tocTree->setCurrentItem(item);
                m_tocTree->scrollToItem(item);
            }
            break;
        }
    }
}

void MdViewerWidget::updateNavButtons()
{
    m_btnBack->setEnabled(m_historyIndex > 0);
    m_btnFwd->setEnabled(m_historyIndex >= 0 && m_historyIndex + 1 < m_history.size());
}

void MdViewerWidget::updateStatsLabel()
{
    const int lines = m_rawUtf8.isEmpty() ? 0 : int(m_rawUtf8.count('\n')) + 1;
    static const QRegularExpression wordRe(QStringLiteral("\\S+"));
    const QString text = QString::fromUtf8(m_rawUtf8);
    int words = 0;
    auto it = wordRe.globalMatch(text);
    while (it.hasNext()) {
        it.next();
        ++words;
    }
    m_statsLabel->setText(QStringLiteral("%1 lines \u00B7 %2 words").arg(lines).arg(words));
    m_statsLabel->setVisible(width() >= 660);
}

void MdViewerWidget::updateZoomLabel()
{
    m_btnZoomReset->setText(QString::number(MdSettings::get().zoom) + u'%');
}

void MdViewerWidget::watchCurrentFile()
{
    if (!m_watcher->files().isEmpty())
        m_watcher->removePaths(m_watcher->files());
    if (!m_filePath.isEmpty() && QFileInfo::exists(m_filePath))
        m_watcher->addPath(m_filePath);
}

void MdViewerWidget::reloadCurrentFile()
{
    if (m_filePath.isEmpty())
        return;
    QFile f(m_filePath);
    if (!f.open(QIODevice::ReadOnly))
        return;
    m_rawUtf8 = decodeFileToUtf8(f.readAll());
    m_browser->clearImageCaches();
    watchCurrentFile();
    rerender(true);
    updateStatsLabel();
}

void MdViewerWidget::navigateBack()
{
    if (m_historyIndex <= 0)
        return;
    m_history[m_historyIndex].scrollY = m_browser->verticalScrollBar()->value();
    --m_historyIndex;
    const HistoryEntry &e = m_history[m_historyIndex];
    if (e.filePath == m_filePath) {
        m_browser->verticalScrollBar()->setValue(e.scrollY);
        updateNavButtons();
    } else {
        openPathInternal(e.filePath, QString(), false, e.scrollY);
    }
}

void MdViewerWidget::navigateForward()
{
    if (m_historyIndex < 0 || m_historyIndex + 1 >= m_history.size())
        return;
    m_history[m_historyIndex].scrollY = m_browser->verticalScrollBar()->value();
    ++m_historyIndex;
    const HistoryEntry &e = m_history[m_historyIndex];
    if (e.filePath == m_filePath) {
        m_browser->verticalScrollBar()->setValue(e.scrollY);
        updateNavButtons();
    } else {
        openPathInternal(e.filePath, QString(), false, e.scrollY);
    }
}

void MdViewerWidget::handleLink(const QUrl &url)
{
    const QString raw = url.toString();

    // 1. In-document anchor link (#section)
    if (raw.startsWith(u'#')) {
        QString anchor = QUrl::fromPercentEncoding(raw.mid(1).toUtf8());
        auto foldDiacritics = [](const QString &in) {
            QString out;
            const QString decomposed = in.toLower().normalized(QString::NormalizationForm_KD);
            for (const QChar c : decomposed) {
                if (c == u'\u0142')
                    out += u'l';
                else if (c.category() != QChar::Mark_NonSpacing)
                    out += c;
            }
            return out;
        };
        bool exactMatch = false;
        for (const TocEntry &e : m_toc) {
            if (e.anchor == anchor) {
                exactMatch = true;
                break;
            }
        }
        if (!exactMatch) {
            const QString folded = foldDiacritics(anchor);
            for (const TocEntry &e : m_toc) {
                if (foldDiacritics(e.anchor) == folded) {
                    anchor = e.anchor;
                    break;
                }
            }
        }
        if (m_historyIndex >= 0) {
            m_history[m_historyIndex].scrollY = m_browser->verticalScrollBar()->value();
            while (m_history.size() > m_historyIndex + 1)
                m_history.removeLast();
            m_history.append({m_filePath, anchor, 0});
            m_historyIndex = m_history.size() - 1;
            updateNavButtons();
        }
        m_browser->scrollToAnchor(anchor);
        return;
    }

    // 2. Wiki link ([[Page]] -> wiki:Page)
    if (url.scheme() == QLatin1String("wiki")) {
        const QString target = raw.mid(5).trimmed();
        const QDir dir(QFileInfo(m_filePath).absolutePath());
        const QStringList candidates = {
            dir.filePath(target),
            dir.filePath(target + QStringLiteral(".md")),
            dir.filePath(target + QStringLiteral(".markdown")),
        };
        for (const QString &cand : candidates) {
            if (QFileInfo::exists(cand) && QFileInfo(cand).isFile()) {
                openPathInternal(cand, QString(), true);
                return;
            }
        }
        return;
    }

    // 3. External URL (http, https, mailto, etc.)
    if (!url.scheme().isEmpty() && !url.isLocalFile()) {
        QDesktopServices::openUrl(url);
        return;
    }

    // 4. Local relative or absolute file path
    const QString fragment = url.fragment();
    QString path = url.isLocalFile() ? url.toLocalFile() : QUrl::fromPercentEncoding(url.path().toUtf8());
    if (!QFileInfo(path).isAbsolute() && !m_filePath.isEmpty())
        path = QDir(QFileInfo(m_filePath).absolutePath()).filePath(path);

    if (QFileInfo::exists(path) && QFileInfo(path).isFile()) {
        if (isMarkdownExtension(path)) {
            openPathInternal(path, fragment, true);
            return;
        }
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
    }
}

void MdViewerWidget::adjustZoom(int deltaSteps)
{
    auto &st = MdSettings::get();
    st.zoom = qBound(40, st.zoom + deltaSteps * kZoomStep, 300);
    st.save();
    m_browser->setZoomPercent(st.zoom);
    updateZoomLabel();
    rerender(true);
}

void MdViewerWidget::resetZoom()
{
    auto &st = MdSettings::get();
    st.zoom = 100;
    st.save();
    m_browser->setZoomPercent(100);
    updateZoomLabel();
    rerender(true);
}

void MdViewerWidget::cycleTheme()
{
    auto &st = MdSettings::get();
    st.theme = (st.theme + 1) % 3;
    st.save();
    applyThemeChrome();
    rerender(true);
}

void MdViewerWidget::setThemeOverride(int themeMode)
{
    auto &st = MdSettings::get();
    st.theme = qBound(0, themeMode, 2);
    applyThemeChrome();
    rerender(true);
}

void MdViewerWidget::setTocVisible(bool visible)
{
    auto &st = MdSettings::get();
    st.toc = visible;
    m_btnToc->setChecked(visible);
    m_tocTree->setVisible(visible && !m_toc.isEmpty());
    if (visible)
        m_splitter->setSizes({st.tocWidth, qMax(200, width() - st.tocWidth)});
}

void MdViewerWidget::setSourceMode(bool raw)
{
    m_sourceMode = raw;
    m_btnSource->setChecked(raw);
    rerender(true);
}

void MdViewerWidget::toggleToc()
{
    auto &st = MdSettings::get();
    st.toc = !st.toc;
    st.save();
    m_btnToc->setChecked(st.toc);
    const bool show = st.toc && !m_toc.isEmpty();
    m_tocTree->setVisible(show);
    if (show)
        m_splitter->setSizes({st.tocWidth, qMax(200, width() - st.tocWidth)});
}

void MdViewerWidget::toggleSource()
{
    m_sourceMode = !m_sourceMode;
    m_btnSource->setChecked(m_sourceMode);
    rerender(true);
}

void MdViewerWidget::toggleWidth()
{
    auto &st = MdSettings::get();
    st.limitWidth = !st.limitWidth;
    st.save();
    m_btnWidth->setChecked(st.limitWidth);
    m_browser->setLimitWidth(st.limitWidth);
}

void MdViewerWidget::toggleRemoteImages()
{
    auto &st = MdSettings::get();
    st.remoteImages = !st.remoteImages;
    st.save();
    m_btnRemote->setChecked(st.remoteImages);
    m_browser->setRemoteImagesEnabled(st.remoteImages);
    m_browser->clearImageCaches();
    rerender(true);
}

// ------------------------------------------------------------ search / print
void MdViewerWidget::openFindBar()
{
    m_findBar->setVisible(true);
    const QString sel = m_browser->textCursor().selectedText().trimmed();
    if (!sel.isEmpty() && !sel.contains(u'\n') && sel.size() < 80)
        m_findEdit->setText(sel);
    m_findEdit->setFocus();
    m_findEdit->selectAll();
}

void MdViewerWidget::closeFindBar()
{
    m_findBar->setVisible(false);
    m_browser->setExtraSelections({});
    m_browser->setFocus();
}

void MdViewerWidget::highlightAllMatches(const QString &query, bool matchCase, bool wholeWords)
{
    QList<QTextEdit::ExtraSelection> extras;
    if (query.isEmpty()) {
        m_browser->setExtraSelections(extras);
        m_findCount->clear();
        return;
    }

    QTextDocument::FindFlags ff;
    if (matchCase)
        ff |= QTextDocument::FindCaseSensitively;
    if (wholeWords)
        ff |= QTextDocument::FindWholeWords;

    const MdPalette pal = isDarkActive() ? MdPalette::darkPalette() : MdPalette::lightPalette();
    QTextCharFormat fmt;
    fmt.setBackground(QColor(pal.markBg));

    QTextCursor cur(m_browser->document());
    int count = 0;
    constexpr int kMaxHighlights = 500;
    while (!(cur = m_browser->document()->find(query, cur, ff)).isNull()) {
        ++count;
        if (extras.size() < kMaxHighlights) {
            QTextEdit::ExtraSelection es;
            es.cursor = cur;
            es.format = fmt;
            extras.append(es);
        }
        if (count >= 2000)
            break;
    }
    m_browser->setExtraSelections(extras);
    if (count == 0)
        m_findCount->setText(tr("No match"));
    else if (count >= 2000)
        m_findCount->setText(QStringLiteral("2000+"));
    else
        m_findCount->setText(tr("%1 found").arg(count));
}

void MdViewerWidget::runFindBarSearch(bool backwards, bool fromStart)
{
    const QString q = m_findEdit->text();
    const bool matchCase = m_findCase->isChecked();
    const bool wholeWords = m_findWord->isChecked();
    highlightAllMatches(q, matchCase, wholeWords);
    if (q.isEmpty())
        return;

    QTextDocument::FindFlags ff;
    if (backwards)
        ff |= QTextDocument::FindBackward;
    if (matchCase)
        ff |= QTextDocument::FindCaseSensitively;
    if (wholeWords)
        ff |= QTextDocument::FindWholeWords;

    if (fromStart) {
        QTextCursor c = m_browser->textCursor();
        c.movePosition(QTextCursor::Start);
        m_browser->setTextCursor(c);
    }

    if (!m_browser->find(q, ff)) {
        // Wrap around
        QTextCursor c = m_browser->textCursor();
        c.movePosition(backwards ? QTextCursor::End : QTextCursor::Start);
        m_browser->setTextCursor(c);
        m_browser->find(q, ff);
    }
}

void MdViewerWidget::copySelection()
{
    m_browser->copy();
}

void MdViewerWidget::selectAll()
{
    m_browser->selectAll();
}

void MdViewerWidget::setScrollPercent(int percent)
{
    QScrollBar *sb = m_browser->verticalScrollBar();
    const int p = qBound(0, percent, 100);
    sb->setValue((sb->maximum() * p) / 100);
}

bool MdViewerWidget::searchText(const QString &query, int wlxFlags)
{
    if (query.isEmpty())
        return false;
    QTextDocument::FindFlags ff;
    if (wlxFlags & lcs_matchcase)
        ff |= QTextDocument::FindCaseSensitively;
    if (wlxFlags & lcs_wholewords)
        ff |= QTextDocument::FindWholeWords;
    if (wlxFlags & lcs_backwards)
        ff |= QTextDocument::FindBackward;

    const bool first = (wlxFlags & lcs_findfirst) != 0 || query != m_lastWlxQuery;
    m_lastWlxQuery = query;
    if (first) {
        QTextCursor c = m_browser->textCursor();
        c.movePosition((wlxFlags & lcs_backwards) ? QTextCursor::End : QTextCursor::Start);
        m_browser->setTextCursor(c);
    }

    if (m_browser->find(query, ff))
        return true;

    // Wrap once if searching incrementally
    if (!first) {
        QTextCursor c = m_browser->textCursor();
        c.movePosition((wlxFlags & lcs_backwards) ? QTextCursor::End : QTextCursor::Start);
        m_browser->setTextCursor(c);
        return m_browser->find(query, ff);
    }
    return false;
}

bool MdViewerWidget::printDocument()
{
    QPrinter printer(QPrinter::HighResolution);
    QPrintDialog dlg(&printer, this);
    dlg.setWindowTitle(tr("Print Markdown"));
    if (dlg.exec() != QDialog::Accepted)
        return false;
    m_browser->print(&printer);
    return true;
}

void MdViewerWidget::attachStandaloneWindowFilter()
{
    if (!isStandaloneViewerWindow())
        return;
    QWidget *top = window();
    if (!top || top == this || top == m_watchedTopWindow)
        return;
    if (m_watchedTopWindow)
        m_watchedTopWindow->removeEventFilter(this);
    m_watchedTopWindow = top;
    m_watchedTopWindow->installEventFilter(this);
}

bool MdViewerWidget::handleViewerKeyEvent(QKeyEvent *ke, bool fromOuterWindow)
{
    const Qt::KeyboardModifiers mods = ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
    const int key = ke->key();

    if (mods == Qt::ControlModifier) {
        if (key == Qt::Key_F) {
            openFindBar();
            return true;
        }
        if (key == Qt::Key_T) {
            toggleToc();
            return true;
        }
        if (key == Qt::Key_U) {
            toggleSource();
            return true;
        }
        if (key == Qt::Key_Plus || key == Qt::Key_Equal) {
            adjustZoom(1);
            return true;
        }
        if (key == Qt::Key_Minus) {
            adjustZoom(-1);
            return true;
        }
        if (key == Qt::Key_0) {
            resetZoom();
            return true;
        }
        if (key == Qt::Key_P) {
            printDocument();
            return true;
        }
        if ((key == Qt::Key_Home || key == Qt::Key_End) && !m_findEdit->hasFocus()) {
            if (QScrollBar *sb = m_browser->verticalScrollBar())
                sb->setValue(key == Qt::Key_Home ? sb->minimum() : sb->maximum());
            return true;
        }
    } else if (mods == Qt::AltModifier) {
        if (key == Qt::Key_Left) {
            navigateBack();
            return true;
        }
        if (key == Qt::Key_Right) {
            navigateForward();
            return true;
        }
    } else if (mods == Qt::NoModifier) {
        if (key == Qt::Key_Escape) {
            handleEscape();
            return true;
        }
        if (key == Qt::Key_F5) {
            reloadCurrentFile();
            return true;
        }
        // When Double Commander's Lister window still holds focus after F3 open,
        // forward navigation keys straight to the document viewer.
        if (fromOuterWindow && !m_findEdit->hasFocus() && !m_tocTree->hasFocus()) {
            switch (key) {
            case Qt::Key_PageDown:
            case Qt::Key_PageUp:
            case Qt::Key_Home:
            case Qt::Key_End:
            case Qt::Key_Up:
            case Qt::Key_Down:
            case Qt::Key_Space:
                m_browser->setFocus(Qt::OtherFocusReason);
                QCoreApplication::sendEvent(m_browser, ke);
                return true;
            default:
                break;
            }
        }
    }
    return false;
}

void MdViewerWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    QTimer::singleShot(0, this, [this]() {
        attachStandaloneWindowFilter();
        const double dpr = m_browser ? m_browser->devicePixelRatioF() : devicePixelRatioF();
        if (m_hasMathFormulas && qAbs(dpr - m_lastRenderedDpr) > 0.01)
            rerender(true);
        if (isStandaloneViewerWindow() && !m_findBar->isVisible())
            m_browser->setFocus(Qt::OtherFocusReason);
    });
    // Second pass after Lazarus/Wayland window activation settles
    QTimer::singleShot(60, this, [this]() {
        attachStandaloneWindowFilter();
        const double dpr = m_browser ? m_browser->devicePixelRatioF() : devicePixelRatioF();
        if (m_hasMathFormulas && qAbs(dpr - m_lastRenderedDpr) > 0.01)
            rerender(true);
        if (isStandaloneViewerWindow() && !m_findBar->isVisible() && !m_tocTree->hasFocus())
            m_browser->setFocus(Qt::OtherFocusReason);
    });
}

// ------------------------------------------------------------------- events
bool MdViewerWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        setGeometry(parentWidget()->rect());
    } else if (watched == m_watchedTopWindow && event->type() == QEvent::WindowActivate) {
        const double dpr = m_browser ? m_browser->devicePixelRatioF() : devicePixelRatioF();
        if (m_hasMathFormulas && qAbs(dpr - m_lastRenderedDpr) > 0.01)
            rerender(true);
        if (isStandaloneViewerWindow() && !m_findBar->isVisible() && !m_tocTree->hasFocus())
            m_browser->setFocus(Qt::OtherFocusReason);
    } else if (event->type() == QEvent::ShortcutOverride) {
        auto *ke = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers mods = ke->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
        const int key = ke->key();
        const bool wantOverride =
            (mods == Qt::ControlModifier &&
             (key == Qt::Key_F || key == Qt::Key_T || key == Qt::Key_U || key == Qt::Key_P ||
              key == Qt::Key_Plus || key == Qt::Key_Equal || key == Qt::Key_Minus || key == Qt::Key_0 ||
              ((key == Qt::Key_Home || key == Qt::Key_End) && !m_findEdit->hasFocus()))) ||
            (mods == Qt::NoModifier && (key == Qt::Key_Escape || key == Qt::Key_F5));
        if (wantOverride) {
            ke->accept();
            return true;
        }
    } else if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (watched == m_findEdit) {
            if (ke->key() == Qt::Key_Escape) {
                closeFindBar();
                return true;
            }
            if ((ke->modifiers() & Qt::ControlModifier) && ke->key() == Qt::Key_F) {
                openFindBar();
                return true;
            }
        } else {
            const bool outer = (watched == m_watchedTopWindow || watched == parentWidget());
            if (handleViewerKeyEvent(ke, outer))
                return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MdViewerWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        handleEscape();
        event->accept();
        return;
    }
    event->ignore();
}

void MdViewerWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    const int w = width();
    m_statsLabel->setVisible(w >= 660);
    // In narrow Ctrl+Q quick-view panes hide TOC automatically to preserve space
    if (w < 420 && m_tocTree->isVisible())
        m_tocTree->setVisible(false);
    else if (w >= 420 && MdSettings::get().toc && !m_toc.isEmpty() && !m_tocTree->isVisible())
        m_tocTree->setVisible(true);
}
