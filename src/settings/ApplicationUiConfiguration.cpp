#include "settings/ApplicationUiConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {

ApplicationUiConfiguration::ApplicationUiConfiguration(Settings& settings) : m_settings{settings}
{
    connect(&settings, &Settings::sigDonated, this, &ApplicationUiConfiguration::donatedChanged);
    connect(&settings, &Settings::sigSettingsSaved, this, &ApplicationUiConfiguration::themeChanged);
}

QString ApplicationUiConfiguration::theme() const
{
    return m_settings.theme();
}

QString ApplicationUiConfiguration::customStylesheet() const
{
    return m_settings.advanced()->customStylesheet();
}

bool ApplicationUiConfiguration::donated() const
{
    return m_settings.donated();
}

void ApplicationUiConfiguration::setDonated(bool donated)
{
    m_settings.setDonated(donated);
}

bool ApplicationUiConfiguration::checkForUpdates() const
{
    return m_settings.checkForUpdates();
}

void ApplicationUiConfiguration::disableUpdateChecks()
{
    m_settings.setCheckForUpdates(false);
    m_settings.saveSettings();
}

QString ApplicationUiConfiguration::startupSection() const
{
    return m_settings.startupSection();
}

QString ApplicationUiConfiguration::settingsFileName() const
{
    return m_settings.settings()->fileName();
}

DirectoryPath ApplicationUiConfiguration::imageCacheDir() const
{
    return m_settings.imageCacheDir();
}

bool ApplicationUiConfiguration::hasUserAdvancedSettings() const
{
    return m_settings.advanced()->isUserDefined();
}

QString ApplicationUiConfiguration::applicationDirectory() const
{
    return Settings::applicationDir();
}

} // namespace mediaelch
