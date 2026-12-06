#include "settings/TitleSortingConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {
QStringList TitleSortingConfiguration::sortTokens() const
{
    return m_settings.ignoreArticlesWhenSorting() ? m_settings.advanced()->sortTokens() : QStringList{};
}
} // namespace mediaelch
