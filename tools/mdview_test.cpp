#include "wlxplugin.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMainWindow>
#include <QMovie>
#include <QPixmap>
#include <QScrollBar>
#include <QSettings>
#include <QStringList>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTimer>
#include <QWheelEvent>

#include <cstdio>
#include <cstring>
#include <dlfcn.h>

using FnDetect = void (*)(char *, int);
using FnSetParams = void (*)(ListDefaultParamStruct *);
using FnLoad = HANDLE (*)(HWND, char *, int);
using FnLoadNext = int (*)(HWND, HWND, char *, int);
using FnClose = void (*)(HWND);
using FnSendCmd = int (*)(HWND, int, int);
using FnSearch = int (*)(HWND, char *, int);

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QString pluginPath = QCoreApplication::applicationDirPath() + QStringLiteral("/mdview.wlx");
    QString mdFile;
    QString screenshotPath;
    bool darkMode = false;
    bool showToc = false;
    bool testEsc = false;
    QStringList expectTexts;
    QStringList rejectTexts;
    int scrollPct = 0;
    int width = 1100;
    int height = 900;

    for (int i = 1; i < argc; ++i) {
        const QString a = QString::fromLocal8Bit(argv[i]);
        if (a == QLatin1String("--plugin") && i + 1 < argc)
            pluginPath = QString::fromLocal8Bit(argv[++i]);
        else if (a == QLatin1String("--screenshot") && i + 1 < argc)
            screenshotPath = QString::fromLocal8Bit(argv[++i]);
        else if (a == QLatin1String("--dark"))
            darkMode = true;
        else if (a == QLatin1String("--toc"))
            showToc = true;
        else if (a == QLatin1String("--test-esc"))
            testEsc = true;
        else if (a == QLatin1String("--expect-text") && i + 1 < argc)
            expectTexts.append(QString::fromLocal8Bit(argv[++i]));
        else if (a == QLatin1String("--reject-text") && i + 1 < argc)
            rejectTexts.append(QString::fromLocal8Bit(argv[++i]));
        else if (a == QLatin1String("--scroll") && i + 1 < argc)
            scrollPct = QString::fromLocal8Bit(argv[++i]).toInt();
        else if (a == QLatin1String("--width") && i + 1 < argc)
            width = QString::fromLocal8Bit(argv[++i]).toInt();
        else if (a == QLatin1String("--height") && i + 1 < argc)
            height = QString::fromLocal8Bit(argv[++i]).toInt();
        else if (!a.startsWith(u'-'))
            mdFile = a;
    }

    if (mdFile.isEmpty()) {
        std::fprintf(stderr,
                     "Usage: %s <file.md> [--plugin path] [--screenshot out.png] [--dark] [--toc]\n"
                     "       [--scroll pct] [--width px] [--height px] [--test-esc]\n"
                     "       [--expect-text str]... [--reject-text str]...\n"
                     "--expect-text / --reject-text fail the run unless the rendered document does /\n"
                     "does not contain the given text (may be repeated).\n",
                     argv[0]);
        return 2;
    }

    void *lib = dlopen(pluginPath.toUtf8().constData(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) {
        std::fprintf(stderr, "dlopen failed: %s\n", dlerror());
        return 1;
    }

    auto sym = [lib](const char *name) {
        void *p = dlsym(lib, name);
        if (!p)
            std::fprintf(stderr, "Missing symbol: %s\n", name);
        return p;
    };

    auto fnDetect = reinterpret_cast<FnDetect>(sym("ListGetDetectString"));
    auto fnSetParams = reinterpret_cast<FnSetParams>(sym("ListSetDefaultParams"));
    auto fnLoad = reinterpret_cast<FnLoad>(sym("ListLoad"));
    auto fnLoadNext = reinterpret_cast<FnLoadNext>(sym("ListLoadNext"));
    auto fnClose = reinterpret_cast<FnClose>(sym("ListCloseWindow"));
    auto fnSendCmd = reinterpret_cast<FnSendCmd>(sym("ListSendCommand"));
    auto fnSearch = reinterpret_cast<FnSearch>(sym("ListSearchText"));
    if (!fnDetect || !fnSetParams || !fnLoad || !fnLoadNext || !fnClose || !fnSendCmd || !fnSearch)
        return 1;

    char detect[512]{};
    fnDetect(detect, sizeof(detect));
    std::printf("DetectString: %s\n", detect);

    QTemporaryDir tmpDir;
    ListDefaultParamStruct dps{};
    dps.size = sizeof(dps);
    dps.PluginInterfaceVersionLow = 0;
    dps.PluginInterfaceVersionHi = 2;
    const QByteArray iniName = tmpDir.filePath(QStringLiteral("doublecmd.ini")).toUtf8();
    std::strncpy(dps.DefaultIniName, iniName.constData(), MAX_PATH - 1);
    fnSetParams(&dps);

    if (showToc || darkMode) {
        QSettings ini(tmpDir.filePath(QStringLiteral("mdview.ini")), QSettings::IniFormat);
        ini.beginGroup(QStringLiteral("MDView"));
        ini.setValue(QStringLiteral("Toc"), showToc);
        ini.setValue(QStringLiteral("Theme"), darkMode ? 2 : 1);
    }

    QMainWindow win;
    win.setWindowTitle(QStringLiteral("dc-mdview test — ") + QFileInfo(mdFile).fileName());
    auto *host = new QWidget(&win);
    win.setCentralWidget(host);
    win.resize(width, height);

    QByteArray pathUtf8 = QFileInfo(mdFile).absoluteFilePath().toUtf8();
    const int flags = darkMode ? lcp_darkmode : 0;

    // Same order as Double Commander: ListLoad runs on a not-yet-shown Lister
    // window, which is only shown and resized afterwards.
    QElapsedTimer timer;
    timer.start();
    HANDLE h = fnLoad(host, pathUtf8.data(), flags);
    const qint64 coldUs = timer.nsecsElapsed() / 1000;
    if (!h) {
        std::fprintf(stderr, "ListLoad returned NULL for %s\n", pathUtf8.constData());
        return 1;
    }
    std::printf("Cold ListLoad: %.2f ms\n", coldUs / 1000.0);

    win.show();
    {
        QElapsedTimer settle;
        settle.start();
        while (settle.elapsed() < 200)
            QApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    {
        auto *tb = win.findChild<QTextBrowser *>();
        const int initialScroll = tb ? tb->verticalScrollBar()->value() : -1;
        const int maxScroll = tb ? tb->verticalScrollBar()->maximum() : -1;
        std::printf("Initial position after open: scrollY=%d of %d (%s)\n", initialScroll, maxScroll,
                    initialScroll == 0 ? "PASS" : "FAIL");
        if (initialScroll != 0) {
            fnClose(h);
            return 1;
        }
    }

    // Measure warm ListLoadNext (Ctrl+Q / N/P switching)
    timer.restart();
    const int nextRes = fnLoadNext(host, h, pathUtf8.data(), flags);
    const qint64 warmUs = timer.nsecsElapsed() / 1000;
    std::printf("Warm ListLoadNext: %.2f ms (rc=%d)\n", warmUs / 1000.0, nextRes);
    if (nextRes != LISTPLUGIN_OK) {
        std::fprintf(stderr, "FAIL: ListLoadNext could not reload %s\n", pathUtf8.constData());
        fnClose(h);
        return 1;
    }

    // Smoke-test WLX search and scroll commands
    QByteArray q = "Markdown";
    const int searchRc = fnSearch(h, q.data(), lcs_findfirst);
    std::printf("ListSearchText(\"Markdown\"): rc=%d\n", searchRc);

    // Assertions on the rendered document, driven through the plugin's own search.
    bool contentOk = true;
    const auto checkText = [&](const QString &text, bool mustBeFound) {
        QByteArray needle = text.toUtf8();
        const bool found = fnSearch(h, needle.data(), lcs_findfirst | lcs_matchcase) == LISTPLUGIN_OK;
        const bool pass = (found == mustBeFound);
        std::printf("%s \"%s\": %s\n", mustBeFound ? "Expect text" : "Reject text", needle.constData(),
                    pass ? "PASS" : "FAIL");
        contentOk = contentOk && pass;
    };
    for (const QString &t : expectTexts)
        checkText(t, true);
    for (const QString &t : rejectTexts)
        checkText(t, false);
    if (!contentOk) {
        std::fprintf(stderr, "FAIL: rendered content does not match --expect-text/--reject-text\n");
        fnClose(h);
        return 1;
    }

    // Reload cleanly for unhighlighted screenshot, then scroll to requested %
    if (!screenshotPath.isEmpty()) {
        fnLoadNext(host, h, pathUtf8.data(), flags);
        fnSendCmd(h, lc_setpercent, scrollPct);
    } else {
        fnSendCmd(h, lc_setpercent, 0);
    }
    QApplication::processEvents();

    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(100, [&]() {
            const QPixmap pm = win.grab();
            const bool ok = pm.save(screenshotPath);
            std::printf("Saved screenshot %s: %s (%dx%d)\n", screenshotPath.toUtf8().constData(),
                        ok ? "OK" : "FAIL", pm.width(), pm.height());
            fnClose(h);
            app.quit();
        });
        const int rc = app.exec();
        dlclose(lib);
        return rc;
    }

    if (testEsc) {
        QTimer::singleShot(100, [&]() {
            auto *tb = win.findChild<QTextBrowser *>();
            auto *sb = tb ? tb->verticalScrollBar() : nullptr;
            if (!tb || !sb) {
                std::fprintf(stderr, "FAIL: missing QTextBrowser/QScrollBar\n");
                app.exit(1);
                return;
            }

            // 1. PageDown immediately after open (even if sent to top-level window!)
            QKeyEvent pgdn(QEvent::KeyPress, Qt::Key_PageDown, Qt::NoModifier);
            QApplication::sendEvent(&win, &pgdn);
            QApplication::processEvents();
            const int afterPgDn = sb->value();
            std::printf("PageDown test: scrollY=%d (%s)\n", afterPgDn, afterPgDn > 0 ? "PASS" : "FAIL");
            if (afterPgDn <= 0) {
                app.exit(1);
                return;
            }

            // 2. PageUp back to top
            QKeyEvent pgup(QEvent::KeyPress, Qt::Key_PageUp, Qt::NoModifier);
            QApplication::sendEvent(&win, &pgup);
            QApplication::processEvents();
            std::printf("PageUp test: scrollY=%d (%s)\n", sb->value(), sb->value() == 0 ? "PASS" : "FAIL");
            if (sb->value() != 0) {
                app.exit(1);
                return;
            }

            // 2b. Ctrl+End jumps to bottom, Ctrl+Home jumps back to top
            QKeyEvent ctrlEnd(QEvent::KeyPress, Qt::Key_End, Qt::ControlModifier);
            QApplication::sendEvent(&win, &ctrlEnd);
            QApplication::processEvents();
            const int afterCtrlEnd = sb->value();
            std::printf("Ctrl+End test: scrollY=%d of %d (%s)\n", afterCtrlEnd, sb->maximum(),
                        afterCtrlEnd == sb->maximum() && afterCtrlEnd > 0 ? "PASS" : "FAIL");
            if (afterCtrlEnd != sb->maximum() || afterCtrlEnd <= 0) {
                app.exit(1);
                return;
            }

            QKeyEvent ctrlHome(QEvent::KeyPress, Qt::Key_Home, Qt::ControlModifier);
            QApplication::sendEvent(tb, &ctrlHome);
            QApplication::processEvents();
            std::printf("Ctrl+Home test: scrollY=%d (%s)\n", sb->value(), sb->value() == 0 ? "PASS" : "FAIL");
            if (sb->value() != 0) {
                app.exit(1);
                return;
            }

            // 3. Mouse wheel on far-left dark margin (x=10)
            const QPointF marginPos(10.0, 200.0);
            QWheelEvent wheel(marginPos, tb->viewport()->mapToGlobal(marginPos), QPoint(0, 0), QPoint(0, -120),
                              Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
            QApplication::sendEvent(tb->viewport(), &wheel);
            QApplication::processEvents();
            std::printf("Margin wheel scroll test: scrollY=%d (%s)\n", sb->value(), sb->value() > 0 ? "PASS" : "FAIL");
            if (sb->value() <= 0) {
                app.exit(1);
                return;
            }

            // 3b. Verify animated GIF playback if the document contains one
            if (auto *movie = tb->findChild<QMovie *>()) {
                const int startFrame = movie->currentFrameNumber();
                QElapsedTimer animWait;
                animWait.start();
                while (animWait.elapsed() < 350 && movie->currentFrameNumber() == startFrame)
                    QApplication::processEvents(QEventLoop::AllEvents, 20);
                const bool animOk = (movie->state() == QMovie::Running) && (movie->currentFrameNumber() != startFrame);
                std::printf("Animated GIF test: frame %d -> %d (%s)\n", startFrame, movie->currentFrameNumber(),
                            animOk ? "PASS" : "FAIL");
                if (!animOk) {
                    app.exit(1);
                    return;
                }
            }

            // 4. Ctrl+F opens find bar even when sent to top-level window
            QKeyEvent ctrlF(QEvent::KeyPress, Qt::Key_F, Qt::ControlModifier);
            QApplication::sendEvent(&win, &ctrlF);
            QApplication::processEvents();
            auto *findEdit = win.findChild<QLineEdit *>();
            const bool findOpen = findEdit && findEdit->isVisible();
            std::printf("Ctrl+F find bar test: %s\n", findOpen ? "PASS" : "FAIL");
            if (!findOpen) {
                app.exit(1);
                return;
            }

            // 5. First Esc closes find bar (window stays open)
            QKeyEvent esc1(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QApplication::sendEvent(findEdit, &esc1);
            QApplication::processEvents();
            if (findEdit->isVisible() || !win.isVisible()) {
                std::fprintf(stderr, "FAIL: First Esc should close find bar only\n");
                app.exit(1);
                return;
            }
            std::printf("Esc closes find bar test: PASS\n");

            // 6. Second Esc closes standalone viewer window
            QKeyEvent esc2(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
            QApplication::sendEvent(&win, &esc2);

            // Armed only now: started earlier, the watchdog could fire inside one of the
            // processEvents() calls above, while the window is still supposed to be open.
            QTimer::singleShot(700, &app, [&]() {
                if (win.isVisible()) {
                    std::fprintf(stderr, "FAIL: Second Esc did not close viewer window!\n");
                    app.exit(1);
                }
            });
        });
        const int rc = app.exec();
        std::printf("Esc close test: %s\n", rc == 0 ? "PASS" : "FAIL");
        fnClose(h);
        dlclose(lib);
        return rc;
    }

    const int rc = app.exec();
    fnClose(h);
    dlclose(lib);
    return rc;
}
