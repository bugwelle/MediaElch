#pragma once

#include "media/MediaInfoFile.h"
#include "scrapers/ScraperInfos.h"

#include <QMap>
#include <QMutex>
#include <QStringList>
#include <memory>

class Settings;
class NameFormatter;

namespace mediaelch {

class MediaControllerConfiguration
{
public:
    explicit MediaControllerConfiguration(Settings& settings);

    ELCH_NODISCARD bool autoLoadStreamDetails() const;
    ELCH_NODISCARD MediaInfoConfig mediaInfo() const;
    ELCH_NODISCARD std::shared_ptr<const NameFormatter> nameFormatter() const;

protected:
    Settings& m_settings;

private:
    mutable QMutex m_formatterMutex;
    mutable QStringList m_excludeWords;
    mutable std::shared_ptr<const NameFormatter> m_formatter;
};

class MovieControllerConfiguration : public MediaControllerConfiguration
{
public:
    explicit MovieControllerConfiguration(Settings& settings);

    ELCH_NODISCARD QMap<MovieScraperInfo, QString> detailScraperMap() const;
    ELCH_NODISCARD bool usePlotForOutline() const;
    ELCH_NODISCARD bool ignoreDuplicateOriginalTitle() const;
    ELCH_NODISCARD bool downloadActorImages() const;
};

} // namespace mediaelch
