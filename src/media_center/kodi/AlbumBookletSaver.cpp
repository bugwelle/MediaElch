#include "AlbumBookletSaver.h"

#include "data/music/Album.h"
#include "log/Log.h"

#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QTemporaryDir>

namespace mediaelch {
namespace kodi {

bool saveAlbumBooklet(Album& album)
{
    auto* model = album.bookletModel();
    if (!model->hasChanged()) {
        return true;
    }

    if (!album.path().isValid()) {
        return false;
    }
    const QDir booklet(album.path().subDir("booklet").toString());
    if (!QDir().mkpath(booklet.absolutePath())) {
        return false;
    }
    QTemporaryDir staging(album.path().filePath(".mediaelch-booklet-XXXXXX"));
    if (!staging.isValid()) {
        return false;
    }

    struct Replacement
    {
        Image* image;
        QString staged;
        QString destination;
    };
    QVector<Replacement> replacements;
    QSet<QString> originals;
    for (Image* image : model->images()) {
        if (image->filePath().isValid()) {
            const QString path = image->filePath().toString();
            // Imported files outside the booklet directory must never be removed.
            if (QFileInfo(path).absolutePath() == booklet.absolutePath() && QFileInfo::exists(path)) {
                originals.insert(path);
            }
        }
        if (image->deletion()) {
            continue;
        }

        image->load();
        const QByteArray data = image->rawData();
        if (data.isEmpty()) {
            return false;
        }
        const QString name = QString("booklet%1.jpg").arg(replacements.size() + 1, 2, 10, QChar('0'));
        const QString staged = staging.filePath(name);
        QFile file(staged);
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.flush()) {
            return false;
        }
        replacements.push_back({image, staged, booklet.filePath(name)});
    }

    // Refuse to overwrite entries that were not loaded into this booklet model.
    for (const auto& replacement : replacements) {
        const QFileInfo target(replacement.destination);
        if ((target.exists() || target.isSymLink()) && !originals.contains(replacement.destination)) {
            return false;
        }
    }

    QVector<QPair<QString, QString>> backups;
    QStringList installed;
    const auto rollback = [&]() {
        bool restored = true;
        for (const QString& path : installed) {
            if (!QFile::remove(path)) {
                restored = false;
            }
        }
        for (const auto& backup : backups) {
            if (!QFile::rename(backup.second, backup.first)) {
                restored = false;
            }
        }
        if (!restored) {
            // Keep the remaining originals available for manual recovery.
            staging.setAutoRemove(false);
            qCCritical(generic) << "Could not restore booklet files; backups remain at" << staging.path();
        }
    };

    for (const QString& original : originals) {
        const QString backup = staging.filePath(QString("original-%1").arg(backups.size()));
        if (!QFile::rename(original, backup)) {
            rollback();
            return false;
        }
        backups.push_back({original, backup});
    }
    for (const auto& replacement : replacements) {
        if (!QFile::rename(replacement.staged, replacement.destination)) {
            rollback();
            return false;
        }
        installed.push_back(replacement.destination);
    }

    for (Image* image : model->images()) {
        if (image->deletion()) {
            image->setFilePath(FilePath{});
        }
    }
    for (const auto& replacement : replacements) {
        replacement.image->setFilePath(FilePath(replacement.destination));
    }
    model->setHasChanged(false);
    return true;
}

} // namespace kodi
} // namespace mediaelch
