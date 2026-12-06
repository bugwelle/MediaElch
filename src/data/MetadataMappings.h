#pragma once
#include <QHash>
#include <QMetaType>
#include <QString>

namespace mediaelch {
struct MetadataMappings
{
    QHash<QString, QString> genres;
    QHash<QString, QString> certifications;
    QHash<QString, QString> studios;
    QHash<QString, QString> countries;
};
} // namespace mediaelch
Q_DECLARE_METATYPE(mediaelch::MetadataMappings)
