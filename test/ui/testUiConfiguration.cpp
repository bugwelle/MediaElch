#include "third_party/catch2/catch.hpp"

#include "media/NameFormatter.h"
#include "settings/ImageDialogConfiguration.h"
#include "settings/ImportUiConfiguration.h"
#include "settings/Settings.h"
#include "ui/small_widgets/MyTableWidgetItem.h"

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

TEST_CASE("Import configuration captures directories without sharing profile state", "[ui][configuration]")
{
    UiSettings first;
    UiSettings second;
    first.setExcludeWords("PROFILE");
    first.directorySettings().setDownloadDirectories({{mediaelch::DirectoryPath(QStringLiteral("/first"))}});
    mediaelch::ImportUiConfiguration config{first};
    mediaelch::ImportUiConfiguration other{second};

    config.tools.setMakeMkvCon("/first/makemkvcon");
    const auto snapshot = config.downloadSearch();
    first.directorySettings().setDownloadDirectories({{mediaelch::DirectoryPath(QStringLiteral("/second"))}});

    CHECK(config.tools.makeMkvCon() == "/first/makemkvcon");
    CHECK(other.tools.makeMkvCon().isEmpty());
    REQUIRE(snapshot.directories.size() == 1);
    CHECK(snapshot.directories.first() == mediaelch::DirectoryPath(QStringLiteral("/first")));
    CHECK(config.downloadSearch().directories.first() == mediaelch::DirectoryPath(QStringLiteral("/second")));
    CHECK(config.formatName("A.PROFILE.Film") == "A Film");
    CHECK(other.formatName("A.PROFILE.Film") == "A PROFILE Film");
}

TEST_CASE("File size table items use an explicit locale and retain numeric sorting", "[ui][configuration]")
{
    MyTableWidgetItem english{1500000.0, QLocale{QLocale::English, QLocale::UnitedStates}};
    MyTableWidgetItem german{1500000.0, QLocale{QLocale::German, QLocale::Germany}};
    MyTableWidgetItem larger{2000000.0, QLocale{QLocale::German, QLocale::Germany}};

    CHECK(english.data(Qt::DisplayRole).toString() == "1.50 MB");
    CHECK(german.data(Qt::DisplayRole).toString() == "1,50 MB");
    CHECK(english.data(Qt::ToolTipRole).toString() == "1.43 MiB");
    CHECK(german.data(Qt::ToolTipRole).toString() == "1,43 MiB");
    CHECK(english < larger);
    CHECK(german < larger);
}
