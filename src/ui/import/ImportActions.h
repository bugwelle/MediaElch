#pragma once

namespace mediaelch {
class ScrapeDialogConfiguration;
class ImportUiConfiguration;
} // namespace mediaelch

#include "data/tv_show/TvShow.h"

#include <QWidget>

namespace Ui {
class ImportActions;
}

class ImportActions : public QWidget
{
    Q_OBJECT

public:
    void setImportConfiguration(mediaelch::ImportUiConfiguration& config) { m_importConfiguration = &config; }
    void setScrapeConfiguration(mediaelch::ScrapeDialogConfiguration& config) { m_scrapeConfiguration = &config; }
    explicit ImportActions(QWidget* parent = nullptr);
    ~ImportActions() override;
    void setButtonEnabled(bool enabled);
    void setBaseName(QString baseName);
    QString baseName();
    void setType(QString type);
    QString type();
    void setTvShow(TvShow* show);
    TvShow* tvShow();
    void setImportDir(QString dir);
    QString importDir();
    void setFiles(QStringList files);
    QStringList files();
    void setExtraFiles(QStringList extraFiles);
    QStringList extraFiles();

signals:
    void sigDelete(QString);
    void sigDialogClosed();

private slots:
    void onImport();
    void onDelete();

private:
    mediaelch::ImportUiConfiguration* m_importConfiguration{nullptr};
    mediaelch::ScrapeDialogConfiguration* m_scrapeConfiguration{nullptr};
    Ui::ImportActions* ui;
    QString m_baseName;
    QString m_type;
    QString m_importDir;
    TvShow* m_tvShow;
    QStringList m_files;
    QStringList m_extraFiles;
};
