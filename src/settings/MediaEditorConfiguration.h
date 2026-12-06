#pragma once

#include "data/ThumbnailDimensions.h"
#include "settings/MediaControllerConfiguration.h"

namespace mediaelch {

class MediaEditorConfiguration : public MediaControllerConfiguration
{
public:
    explicit MediaEditorConfiguration(Settings& settings) : MediaControllerConfiguration(settings) {}

    ELCH_NODISCARD bool downloadActorImages() const;
    ELCH_NODISCARD bool useYoutubePluginUrls() const;
    ELCH_NODISCARD ThumbnailDimensions episodeThumbnailDimensions() const;
};

} // namespace mediaelch
