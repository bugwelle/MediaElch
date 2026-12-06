#pragma once

#include "renamer/Renamer.h"

class Settings;

namespace mediaelch {

class RenamingConfiguration
{
public:
    explicit RenamingConfiguration(Settings& settings) : m_settings{settings} {}

    ELCH_NODISCARD RenamerConfig configuration() const;
    void renamePatterns(RenameType type,
        QString& file,
        QString& multi,
        QString& directory,
        QString& season,
        QString& delimiter) const;
    void renamings(RenameType type, bool& files, bool& folders, bool& seasons, bool& delimiter) const;
    void setRenamePatterns(RenameType type,
        QString file,
        QString multi,
        QString directory,
        QString season,
        QString delimiter);
    void setRenamings(RenameType type, bool files, bool folders, bool seasons, bool delimiter);

private:
    Settings& m_settings;
};

} // namespace mediaelch
