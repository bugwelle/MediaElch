#pragma once

#include "utils/Meta.h"

#include <QObject>
#include <QReadWriteLock>
#include <QRegularExpression>
#include <QStringList>
#include <QVector>

/// Formats names using a cached set of exclusion expressions.
/// Static helpers share a formatter. Explicit instances keep their own word lists
/// and reuse their compiled expressions across files.
class NameFormatter
{
public:
    explicit NameFormatter(QStringList excludeWords);

    ELCH_NODISCARD QString formattedName(QString name, bool replaceDots = true, bool replaceUnderscores = true) const;
    ELCH_NODISCARD QString withoutExcludedWords(QString name) const;

    static NameFormatter& instance();

    static void setExcludeWords(QStringList excludeWords);

    /// \brief Returns a new string with excluded words removed.
    /// \param name name to remove excluded words from
    static QString excludeWords(QString name);

    /// \brief Removes exclude dwords, changes "." and "_" to " " and removes all " - " at the end of the name.
    static QString formatName(QString name, bool replaceDots = true, bool replaceUnderscores = true);

    /// \brief Removes the last part of a name, looking like " - cd1" or "_a"
    static QString removeParts(QString name);

private:
    explicit NameFormatter() = default;

    void configureExcludeWords(QStringList excludeWords);

    static bool lengthLessThan(const QString& s1, const QString& s2);

private:
    QStringList m_allExcludeWords;
    /// \brief Excluded words that contain special characters not suitable for regular expressions.
    QStringList m_excludeWordsNoRegEx;
    QVector<QRegularExpression> m_excludeWordsRegEx;
    mutable QReadWriteLock m_lock;
};
