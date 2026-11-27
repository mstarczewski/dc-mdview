#pragma once

#include <QString>

// Persistent user preferences shared by all viewer instances.
struct MdSettings {
    enum Theme { Auto = 0, Light = 1, Dark = 2 };

    int zoom = 100;            // percent
    int theme = Auto;
    bool toc = false;          // table of contents panel visible
    int tocWidth = 240;
    bool remoteImages = true;  // fetch http(s) images asynchronously
    bool limitWidth = true;    // centered reading column

    static MdSettings &get();
    static void setIniPath(const QString &path);
    void save() const;
};
