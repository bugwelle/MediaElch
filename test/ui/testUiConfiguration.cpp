#include "third_party/catch2/catch.hpp"

#include "media/NameFormatter.h"
#include "settings/ImageDialogConfiguration.h"
#include "settings/Settings.h"

namespace {

class UiSettings : public Settings
{
public:
    UiSettings() : Settings(nullptr) {}

    Value value(const Key& key) override { return values.value(key); }
    void setValue(const Key& key, const Value& value) override { values[key] = value; }
    void setDefaultValue(const Key& key, const Value& value) override
    {
        if (!values.contains(key)) {
            values[key] = value;
        }
    }

private:
    QMap<Key, Value> values;
};

} // namespace

TEST_CASE("Image dialog configuration uses its injected profile", "[ui][configuration]")
{
    UiSettings first;
    UiSettings second;
    first.setExcludeWords("PROFILE");
    ImageDialogConfiguration config{first};
    ImageDialogConfiguration other{second};
    config.init();
    other.init();
    const QString globalName = NameFormatter::formatName("A.PROFILE.Film");

    config.setDialogSize({640, 480});
    config.setDialogPosition({12, 34});
    config.setPreviewSize(ImageType::MoviePoster, 11);
    config.setLastImagePath(mediaelch::DirectoryPath(QStringLiteral("/example/images")));

    CHECK(config.dialogSize() == QSize(640, 480));
    CHECK(config.dialogPosition() == QPoint(12, 34));
    CHECK(config.previewSize(ImageType::MoviePoster) == 11);
    CHECK(config.lastImagePath() == first.lastImagePath());
    CHECK_FALSE(other.dialogSize().isValid());
    CHECK(other.previewSize(ImageType::MoviePoster) == 8);
    CHECK(config.formatSearchText("A.PROFILE.Film") == "A Film");
    CHECK(NameFormatter::formatName("A.PROFILE.Film") == globalName);

    first.setExcludeWords("Film");

    CHECK(config.formatSearchText("A.PROFILE.Film") == "A PROFILE");
}
