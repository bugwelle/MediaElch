#pragma once

#include "utils/Meta.h"
#include <QStringList>

class Settings;
namespace mediaelch {
class TitleSortingConfiguration
{
public:
    explicit TitleSortingConfiguration(Settings& settings) : m_settings{settings} {}
    ELCH_NODISCARD QStringList sortTokens() const;

private:
    Settings& m_settings;
};
} // namespace mediaelch
