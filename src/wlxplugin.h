// Lister (WLX) plugin interface as used by Total Commander / Double Commander.
// Only the parts needed by this plugin. On Linux Double Commander passes UTF-8
// strings and, for the Qt widgetset, a QWidget* as the parent window handle.
#pragma once

#include <cstdint>

#define DCPCALL
#define DCPEXPORT extern "C" __attribute__((visibility("default")))

typedef void *HANDLE;
typedef HANDLE HWND;
typedef void *HBITMAP;
typedef uint32_t DWORD;

#define LISTPLUGIN_OK    0
#define LISTPLUGIN_ERROR 1

// ListSendCommand commands
#define lc_copy       1
#define lc_newparams  2
#define lc_selectall  3
#define lc_setpercent 4

// ShowFlags / lc_newparams parameters
#define lcp_wraptext       1
#define lcp_fittowindow    2
#define lcp_ansi           4
#define lcp_ascii          8
#define lcp_variable       12
#define lcp_forceshow      16
#define lcp_fitlargeronly  32
#define lcp_center         64
#define lcp_darkmode       128
#define lcp_darkmodenative 256

// ListSearchText flags
#define lcs_findfirst  1
#define lcs_matchcase  2
#define lcs_wholewords 4
#define lcs_backwards  8

#define MAX_PATH 260

typedef struct {
    int32_t left, top, right, bottom;
} RECT;

typedef struct {
    int size;
    DWORD PluginInterfaceVersionLow;
    DWORD PluginInterfaceVersionHi;
    char DefaultIniName[MAX_PATH];
} ListDefaultParamStruct;
