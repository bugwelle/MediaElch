#include "settings/ImportUiConfiguration.h"
#include "media/NameFormatter.h"

namespace mediaelch {

ImportUiConfiguration::ImportUiConfiguration(Settings& settings) :
    tools{settings}, renaming{settings}, m_settings{settings}, m_names{settings}
{
    tools.init();
}

DownloadFileSearcher::Config ImportUiConfiguration::downloadSearch() const
{
    DownloadFileSearcher::Config config;
    for (const MediaDirectory& directory : m_settings.directorySettings().downloadDirectories()) {
        config.directories.append(directory.path);
    }
    const AdvancedSettings& advanced = *m_settings.advanced();
    config.importFilters = advanced.movieFilters().fileGlob;
    config.importFilters << advanced.tvShowFilters().fileGlob << advanced.concertFilters().fileGlob;
    config.subtitleFilters = advanced.subtitleFilters().fileGlob;
    return config;
}

QString ImportUiConfiguration::formatName(const QString& name) const
{
    return m_names.nameFormatter()->formattedName(name);
}

QLocale ImportUiConfiguration::locale() const
{
    return m_settings.advanced()->locale();
}

QSize ImportUiConfiguration::importDialogSize() const
{
    return m_settings.importDialogSize();
}

void ImportUiConfiguration::setImportDialogSize(QSize value)
{
    m_settings.setImportDialogSize(value);
}

QPoint ImportUiConfiguration::importDialogPosition() const
{
    return m_settings.importDialogPosition();
}

void ImportUiConfiguration::setImportDialogPosition(QPoint value)
{
    m_settings.setImportDialogPosition(value);
}

QSize ImportUiConfiguration::makeMkvDialogSize() const
{
    return m_settings.makeMkvDialogSize();
}

void ImportUiConfiguration::setMakeMkvDialogSize(QSize value)
{
    m_settings.setMakeMkvDialogSize(value);
}

QPoint ImportUiConfiguration::makeMkvDialogPosition() const
{
    return m_settings.makeMkvDialogPosition();
}

void ImportUiConfiguration::setMakeMkvDialogPosition(QPoint value)
{
    m_settings.setMakeMkvDialogPosition(value);
}

bool ImportUiConfiguration::keepDownloadSource() const
{
    return m_settings.keepDownloadSource();
}

void ImportUiConfiguration::setKeepDownloadSource(bool value)
{
    m_settings.setKeepDownloadSource(value);
}

QVector<MediaDirectory> ImportUiConfiguration::movieDirectories() const
{
    return m_settings.directorySettings().movieDirectories();
}

QVector<MediaDirectory> ImportUiConfiguration::tvShowDirectories() const
{
    return m_settings.directorySettings().tvShowDirectories();
}

QVector<MediaDirectory> ImportUiConfiguration::concertDirectories() const
{
    return m_settings.directorySettings().concertDirectories();
}

void ImportUiConfiguration::saveSettings()
{
    m_settings.saveSettings();
}

} // namespace mediaelch
