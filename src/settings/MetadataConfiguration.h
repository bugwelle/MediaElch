#pragma once
#include "data/MetadataMappings.h"
#include "utils/Meta.h"
class Settings;
namespace mediaelch {
class MetadataConfiguration
{
public:
    explicit MetadataConfiguration(Settings& settings) : m_settings{settings} {}
    ELCH_NODISCARD MetadataMappings mappings() const;

private:
    Settings& m_settings;
};
} // namespace mediaelch
