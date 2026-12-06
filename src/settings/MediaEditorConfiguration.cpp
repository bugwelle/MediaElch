#include "settings/MediaEditorConfiguration.h"
#include "settings/Settings.h"

namespace mediaelch {

bool MediaEditorConfiguration::downloadActorImages() const
{
    return m_settings.downloadActorImages();
}

bool MediaEditorConfiguration::useYoutubePluginUrls() const
{
    return m_settings.useYoutubePluginUrls();
}

ThumbnailDimensions MediaEditorConfiguration::episodeThumbnailDimensions() const
{
    return m_settings.advanced()->episodeThumbnailDimensions();
}

} // namespace mediaelch
