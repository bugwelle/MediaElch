#pragma once

#include "media/FileFilter.h"
#include "media/NameFormatter.h"
#include "media/Path.h"

#include <QString>
#include <QThread>

/**
 * \brief The MovieFilesOrganizer class
 */
class MovieFilesOrganizer : public QThread
{
    Q_OBJECT
public:
    struct Config
    {
        mediaelch::FileFilter movieFilter;
        QStringList excludeWords;
    };

    explicit MovieFilesOrganizer(Config config, QObject* parent = nullptr);
    ~MovieFilesOrganizer() override = default;
    void canceled(QString msg);
    void moveToDirs(mediaelch::DirectoryPath dir);

private:
    mediaelch::FileFilter m_filter;
    NameFormatter m_nameFormatter;
};
