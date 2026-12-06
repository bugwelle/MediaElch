#include "settings/LibraryUiConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {

QVector<MediaStatusColumn> LibraryUiConfiguration::mediaStatusColumns() const
{
    return m_settings.mediaStatusColumns();
}

void LibraryUiConfiguration::setMediaStatusColumn(QVector<MediaStatusColumn> columns)
{
    m_settings.setMediaStatusColumn(columns);
    m_settings.saveSettings();
}

bool LibraryUiConfiguration::showMissingEpisodesHint() const
{
    return m_settings.showMissingEpisodesHint();
}

void LibraryUiConfiguration::setShowMissingEpisodesHint(bool show)
{
    m_settings.setShowMissingEpisodesHint(show);
}

QByteArray LibraryUiConfiguration::movieDuplicatesSplitterState() const
{
    return m_settings.movieDuplicatesSplitterState();
}

void LibraryUiConfiguration::setMovieDuplicatesSplitterState(QByteArray state)
{
    m_settings.setMovieDuplicatesSplitterState(state);
}

QString LibraryUiConfiguration::theme() const
{
    return m_settings.theme();
}

} // namespace mediaelch
