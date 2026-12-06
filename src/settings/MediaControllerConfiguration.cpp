#include "settings/MediaControllerConfiguration.h"

#include "media/NameFormatter.h"
#include "settings/Settings.h"

#include <QMutexLocker>

namespace mediaelch {

MediaControllerConfiguration::MediaControllerConfiguration(Settings& settings) : m_settings{settings}
{
}

bool MediaControllerConfiguration::autoLoadStreamDetails() const
{
    return m_settings.autoLoadStreamDetails();
}

MediaInfoConfig MediaControllerConfiguration::mediaInfo() const
{
    const AdvancedSettings& advanced = *m_settings.advanced();
    return {advanced.audioCodecMappings(), advanced.videoCodecMappings()};
}

std::shared_ptr<const NameFormatter> MediaControllerConfiguration::nameFormatter() const
{
    const QStringList words = m_settings.excludeWords();
    QMutexLocker lock(&m_formatterMutex);
    if (!m_formatter || words != m_excludeWords) {
        m_formatter = std::make_shared<NameFormatter>(words);
        m_excludeWords = words;
    }
    return m_formatter;
}

MovieControllerConfiguration::MovieControllerConfiguration(Settings& settings) : MediaControllerConfiguration(settings)
{
}

QMap<MovieScraperInfo, QString> MovieControllerConfiguration::detailScraperMap() const
{
    return m_settings.customMovieScraper();
}

bool MovieControllerConfiguration::usePlotForOutline() const
{
    return m_settings.usePlotForOutline();
}

bool MovieControllerConfiguration::ignoreDuplicateOriginalTitle() const
{
    return m_settings.ignoreDuplicateOriginalTitle();
}

bool MovieControllerConfiguration::downloadActorImages() const
{
    return m_settings.downloadActorImages();
}

} // namespace mediaelch
