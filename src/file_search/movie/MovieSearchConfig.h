#pragma once

#include "media/FileFilter.h"

namespace mediaelch {

struct MovieSearchConfig
{
    FileFilter movieFilter;
    FileFilter subtitleFilter;
};

} // namespace mediaelch
