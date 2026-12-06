#pragma once

#include "model/MovieModel.h"
#include <QByteArray>

class Settings;

namespace mediaelch {

class LibraryUiConfiguration
{
public:
    explicit LibraryUiConfiguration(Settings& settings) : m_settings{settings} {}

    ELCH_NODISCARD QVector<MediaStatusColumn> mediaStatusColumns() const;
    void setMediaStatusColumn(QVector<MediaStatusColumn> columns);
    ELCH_NODISCARD bool showMissingEpisodesHint() const;
    ELCH_NODISCARD QString theme() const;
    void setShowMissingEpisodesHint(bool show);
    ELCH_NODISCARD QByteArray movieDuplicatesSplitterState() const;
    void setMovieDuplicatesSplitterState(QByteArray state);

private:
    Settings& m_settings;
};

} // namespace mediaelch
