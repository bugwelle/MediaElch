#include "settings/RenamingConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {

RenamerConfig RenamingConfiguration::configuration() const
{
    RenamerConfig config;
    config.subtitleFilters = m_settings.advanced()->subtitleFilters();
    for (const DataFileType type : {DataFileType::MovieNfo,
             DataFileType::MoviePoster,
             DataFileType::MovieBackdrop,
             DataFileType::MovieBanner,
             DataFileType::MovieThumb,
             DataFileType::MovieLogo,
             DataFileType::MovieClearArt,
             DataFileType::MovieCdArt,
             DataFileType::ConcertNfo,
             DataFileType::ConcertPoster,
             DataFileType::ConcertBackdrop,
             DataFileType::TvShowEpisodeNfo,
             DataFileType::TvShowEpisodeThumb}) {
        config.dataFiles.insert(type, m_settings.dataFiles(type));
    }
    return config;
}

void RenamingConfiguration::renamePatterns(RenameType type,
    QString& file,
    QString& multi,
    QString& directory,
    QString& season,
    QString& delimiter) const
{
    m_settings.renamePatterns(type, file, multi, directory, season, delimiter);
}

void RenamingConfiguration::renamings(RenameType type, bool& files, bool& folders, bool& seasons, bool& delimiter) const
{
    m_settings.renamings(type, files, folders, seasons, delimiter);
}

void RenamingConfiguration::setRenamePatterns(RenameType type,
    QString file,
    QString multi,
    QString directory,
    QString season,
    QString delimiter)
{
    m_settings.setRenamePatterns(type, file, multi, directory, season, delimiter);
}

void RenamingConfiguration::setRenamings(RenameType type, bool files, bool folders, bool seasons, bool delimiter)
{
    m_settings.setRenamings(type, files, folders, seasons, delimiter);
}

} // namespace mediaelch
