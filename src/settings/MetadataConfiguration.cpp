#include "settings/MetadataConfiguration.h"
#include "settings/Settings.h"
namespace mediaelch {
MetadataMappings MetadataConfiguration::mappings() const
{
    const AdvancedSettings& advanced = *m_settings.advanced();
    return {advanced.genreMappings(),
        advanced.certificationMappings(),
        advanced.studioMappings(),
        advanced.countryMappings()};
}
} // namespace mediaelch
