#pragma once

#include "import/DownloadFileSearcher.h"
#include "settings/ImportSettings.h"
#include "settings/MediaControllerConfiguration.h"
#include "settings/RenamingConfiguration.h"
#include <QLocale>

namespace mediaelch {

class ImportUiConfiguration
{
public:
    explicit ImportUiConfiguration(Settings& settings);

    ImportSettings tools;
    RenamingConfiguration renaming;

    ELCH_NODISCARD DownloadFileSearcher::Config downloadSearch() const;
    ELCH_NODISCARD QString formatName(const QString& name) const;
    ELCH_NODISCARD QLocale locale() const;
    ELCH_NODISCARD QSize importDialogSize() const;
    void setImportDialogSize(QSize value);
    ELCH_NODISCARD QPoint importDialogPosition() const;
    void setImportDialogPosition(QPoint value);
    ELCH_NODISCARD QSize makeMkvDialogSize() const;
    void setMakeMkvDialogSize(QSize value);
    ELCH_NODISCARD QPoint makeMkvDialogPosition() const;
    void setMakeMkvDialogPosition(QPoint value);
    ELCH_NODISCARD bool keepDownloadSource() const;
    void setKeepDownloadSource(bool value);
    ELCH_NODISCARD QVector<MediaDirectory> movieDirectories() const;
    ELCH_NODISCARD QVector<MediaDirectory> tvShowDirectories() const;
    ELCH_NODISCARD QVector<MediaDirectory> concertDirectories() const;
    void saveSettings();

private:
    Settings& m_settings;
    MediaControllerConfiguration m_names;
};

} // namespace mediaelch
