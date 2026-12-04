#pragma once

class Album;

namespace mediaelch {
namespace kodi {

/// Save the booklet in model order, preserving original files if the operation fails.
bool saveAlbumBooklet(Album& album);

} // namespace kodi
} // namespace mediaelch
