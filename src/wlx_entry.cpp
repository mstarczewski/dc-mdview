#include "MdViewerWidget.h"
#include "Settings.h"
#include "wlxplugin.h"

#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QWidget>

#include <cstring>

namespace {

bool shouldAcceptFile(const QString &path, int showFlags)
{
    if (showFlags & lcp_forceshow)
        return true;
    const QString ext = QFileInfo(path).suffix().toLower();
    return ext == QLatin1String("md") || ext == QLatin1String("markdown") || ext == QLatin1String("mdown") ||
           ext == QLatin1String("mkd") || ext == QLatin1String("mkdn") || ext == QLatin1String("mdwn") ||
           ext == QLatin1String("mdtxt") || ext == QLatin1String("rmd") || ext == QLatin1String("qmd");
}

} // namespace

DCPEXPORT void DCPCALL ListGetDetectString(char *DetectString, int maxlen)
{
    static constexpr const char kDetect[] =
        "EXT=\"MD\" | EXT=\"MARKDOWN\" | EXT=\"MDOWN\" | EXT=\"MKD\" | "
        "EXT=\"MKDN\" | EXT=\"MDWN\" | EXT=\"MDTXT\" | EXT=\"RMD\" | EXT=\"QMD\"";
    if (!DetectString || maxlen <= 0)
        return;
    std::strncpy(DetectString, kDetect, size_t(maxlen - 1));
    DetectString[maxlen - 1] = '\0';
}

DCPEXPORT void DCPCALL ListSetDefaultParams(ListDefaultParamStruct *dps)
{
    if (!dps || dps->DefaultIniName[0] == '\0')
        return;
    const QFileInfo fi(QString::fromUtf8(dps->DefaultIniName));
    MdSettings::setIniPath(fi.dir().filePath(QStringLiteral("mdview.ini")));
}

DCPEXPORT HANDLE DCPCALL ListLoad(HWND ParentWin, char *FileToLoad, int ShowFlags)
{
    if (!ParentWin || !FileToLoad)
        return nullptr;

    const QString path = QString::fromUtf8(FileToLoad);
    if (!shouldAcceptFile(path, ShowFlags))
        return nullptr;

    auto *parent = static_cast<QWidget *>(ParentWin);
    auto *viewer = new MdViewerWidget(parent);
    if (!viewer->loadFile(path, ShowFlags)) {
        delete viewer;
        return nullptr;
    }
    viewer->show();
    return static_cast<HANDLE>(viewer);
}

DCPEXPORT int DCPCALL ListLoadNext(HWND ParentWin, HWND PluginWin, char *FileToLoad, int ShowFlags)
{
    Q_UNUSED(ParentWin);
    if (!PluginWin || !FileToLoad)
        return LISTPLUGIN_ERROR;

    const QString path = QString::fromUtf8(FileToLoad);
    if (!shouldAcceptFile(path, ShowFlags))
        return LISTPLUGIN_ERROR;

    auto *viewer = static_cast<MdViewerWidget *>(PluginWin);
    return viewer->loadFile(path, ShowFlags) ? LISTPLUGIN_OK : LISTPLUGIN_ERROR;
}

DCPEXPORT void DCPCALL ListCloseWindow(HWND ListWin)
{
    if (!ListWin)
        return;
    auto *viewer = static_cast<MdViewerWidget *>(ListWin);
    delete viewer;
}

DCPEXPORT int DCPCALL ListSendCommand(HWND ListWin, int Command, int Parameter)
{
    if (!ListWin)
        return LISTPLUGIN_ERROR;
    auto *viewer = static_cast<MdViewerWidget *>(ListWin);
    switch (Command) {
    case lc_copy:
        viewer->copySelection();
        return LISTPLUGIN_OK;
    case lc_selectall:
        viewer->selectAll();
        return LISTPLUGIN_OK;
    case lc_newparams:
        viewer->applyShowFlags(Parameter);
        return LISTPLUGIN_OK;
    case lc_setpercent:
        viewer->setScrollPercent(Parameter);
        return LISTPLUGIN_OK;
    default:
        return LISTPLUGIN_ERROR;
    }
}

DCPEXPORT int DCPCALL ListSearchText(HWND ListWin, char *SearchString, int SearchParameter)
{
    if (!ListWin || !SearchString)
        return LISTPLUGIN_ERROR;
    auto *viewer = static_cast<MdViewerWidget *>(ListWin);
    return viewer->searchText(QString::fromUtf8(SearchString), SearchParameter) ? LISTPLUGIN_OK : LISTPLUGIN_ERROR;
}

DCPEXPORT int DCPCALL ListPrint(HWND ListWin, char *FileToPrint, char *DefPrinter, int PrintFlags, RECT *Margins)
{
    Q_UNUSED(FileToPrint);
    Q_UNUSED(DefPrinter);
    Q_UNUSED(PrintFlags);
    Q_UNUSED(Margins);
    if (!ListWin)
        return LISTPLUGIN_ERROR;
    auto *viewer = static_cast<MdViewerWidget *>(ListWin);
    return viewer->printDocument() ? LISTPLUGIN_OK : LISTPLUGIN_ERROR;
}
