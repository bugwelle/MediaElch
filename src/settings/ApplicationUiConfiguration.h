#pragma once

#include "media/Path.h"
#include <QObject>

class Settings;

namespace mediaelch {

class ApplicationUiConfiguration : public QObject
{
    Q_OBJECT
public:
    explicit ApplicationUiConfiguration(Settings& settings);

    ELCH_NODISCARD bool donated() const;
    ELCH_NODISCARD QString theme() const;
    ELCH_NODISCARD QString customStylesheet() const;
    void setDonated(bool donated);
    ELCH_NODISCARD bool checkForUpdates() const;
    void disableUpdateChecks();
    ELCH_NODISCARD QString startupSection() const;
    ELCH_NODISCARD QString settingsFileName() const;
    ELCH_NODISCARD DirectoryPath imageCacheDir() const;
    ELCH_NODISCARD bool hasUserAdvancedSettings() const;
    ELCH_NODISCARD QString applicationDirectory() const;

signals:
    void donatedChanged(bool donated);
    void themeChanged();

private:
    Settings& m_settings;
};

} // namespace mediaelch
