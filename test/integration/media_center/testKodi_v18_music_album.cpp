#include "test/test_helpers.h"

#include "data/music/Album.h"
#include "media_center/kodi/AlbumBookletSaver.h"
#include "media_center/kodi/AlbumXmlReader.h"
#include "media_center/kodi/AlbumXmlWriter.h"
#include "test/helpers/resource_dir.h"

#include <QDateTime>
#include <QDomDocument>
#include <QFile>
#include <QTemporaryDir>
#include <chrono>

using namespace std::chrono_literals;

/// Reads a file, parses it, executes callback (you can add further checks), then
/// writes the file to a temporary file and compares the created file with the
/// reference file.
template<class Callback>
static void createAndCompareAlbum(const QString& filename, Callback callback)
{
    CAPTURE(filename);

    Album album;

    mediaelch::kodi::AlbumXmlReader reader(album);
    QDomDocument doc;
    doc.setContent(test::readResourceFile(filename));
    CHECK(reader.parseNfoDom(doc));

    mediaelch::kodi::AlbumXmlWriterGeneric writer(mediaelch::KodiVersion(18), album);
    QString actual = writer.getAlbumXml(true).trimmed();
    test::compareXmlAgainstResourceFile(actual, filename);

    callback(album);
}

TEST_CASE("Music Album XML writer for Kodi v18", "[data][music][album][kodi][nfo]")
{
    SECTION("Empty album")
    {
        Album album;
        QString filename = "music/album/kodi_v18_music_album_empty.nfo";
        CAPTURE(filename);

        mediaelch::kodi::AlbumXmlWriterGeneric writer(mediaelch::KodiVersion(18), album);
        QString actual = writer.getAlbumXml(true).trimmed();
        test::compareXmlAgainstResourceFile(actual, filename);
    }

    SECTION("read / write details: High Voltage")
    {
        createAndCompareAlbum("music/album/kodi_v18_music_album_High_Voltage.nfo", [](Album& album) {
            // check some details
            CHECK(album.title() == "High Voltage");
            {
                CAPTURE(album.genres());
                CHECK(album.genres().size() == 2);
                CHECK(album.genres().contains("Hard Rock"));
                CHECK(album.genres().contains("Rock"));
            }
            {
                CAPTURE(album.moods());
                CHECK(album.moods().size() == 2);
                CHECK(album.moods().contains("Energetic"));
                CHECK(album.moods().contains("Really Energetic"));
            }
            {
                CAPTURE(album.styles());
                CHECK(album.styles().size() == 2);
                CHECK(album.styles().contains("Rock/Pop"));
                CHECK(album.styles().contains("Pop/Rock"));
            }
        });
    }

    SECTION("read / write details: High Voltage")
    {
        createAndCompareAlbum("music/album/kodi_v18_music_album_Highway_to_Hell.nfo", [](Album& album) {
            // check some details
            CHECK(album.title() == "Highway to Hell");
        });
    }
}

TEST_CASE("Album booklet saves preserve files and model order", "[music][album][kodi][booklet]")
{
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    REQUIRE(QDir(directory.path()).mkdir("booklet"));
    const QDir booklet(directory.filePath("booklet"));
    Album album{mediaelch::DirectoryPath(directory.path())};
    auto* model = album.bookletModel();
    const auto write = [](const QString& path, const QByteArray& data) {
        QFile file(path);
        REQUIRE(file.open(QIODevice::WriteOnly));
        REQUIRE(file.write(data) == data.size());
    };
    const auto read = [](const QString& path) {
        QFile file(path);
        REQUIRE(file.open(QIODevice::ReadOnly));
        return file.readAll();
    };
    for (const QString& name : {QString("a.jpg"), QString("b.jpg"), QString("c.jpg")}) {
        write(booklet.filePath(name), name.toUtf8());
        auto* image = new Image;
        image->setFilePath(mediaelch::FilePath(booklet.filePath(name)));
        model->addImage(image);
    }
    write(booklet.filePath("notes.txt"), "keep me");

    SECTION("deleting the middle image leaves no duplicate and supports another save")
    {
        model->image(1)->setDeletion(true);

        REQUIRE(mediaelch::kodi::saveAlbumBooklet(album));

        CHECK(read(booklet.filePath("booklet01.jpg")) == "a.jpg");
        CHECK(read(booklet.filePath("booklet02.jpg")) == "c.jpg");
        CHECK(booklet.entryList({"*.jpg"}, QDir::Files).size() == 2);
        CHECK(read(booklet.filePath("notes.txt")) == "keep me");
        CHECK_FALSE(model->hasChanged());
        CHECK(model->image(2)->filePath().toString() == booklet.filePath("booklet02.jpg"));

        model->image(0)->setRawData("edited image");
        model->setHasChanged(true);

        REQUIRE(mediaelch::kodi::saveAlbumBooklet(album));
        CHECK(read(booklet.filePath("booklet01.jpg")) == "edited image");
        CHECK(read(booklet.filePath("booklet02.jpg")) == "c.jpg");
    }

    SECTION("reordering images saves their new order")
    {
        model->move(2, 0);

        REQUIRE(mediaelch::kodi::saveAlbumBooklet(album));

        CHECK(read(booklet.filePath("booklet01.jpg")) == "c.jpg");
        CHECK(read(booklet.filePath("booklet02.jpg")) == "a.jpg");
        CHECK(read(booklet.filePath("booklet03.jpg")) == "b.jpg");
    }

    SECTION("missing sources and destination collisions leave originals and edits intact")
    {
        const bool missingSource = GENERATE(false, true);
        if (missingSource) {
            REQUIRE(QFile::remove(booklet.filePath("c.jpg")));
        } else {
            REQUIRE(booklet.mkdir("booklet02.jpg"));
        }
        model->image(0)->setRawData("edited image");

        CHECK_FALSE(mediaelch::kodi::saveAlbumBooklet(album));

        CHECK(read(booklet.filePath("a.jpg")) == "a.jpg");
        CHECK(read(booklet.filePath("b.jpg")) == "b.jpg");
        CHECK_FALSE(QFile::exists(booklet.filePath("booklet01.jpg")));
        CHECK(model->image(0)->rawData() == "edited image");
        CHECK(model->image(0)->filePath().toString() == booklet.filePath("a.jpg"));
        CHECK(model->hasChanged());
    }

    SECTION("imported sources and unrelated files are preserved")
    {
        const QString imported = directory.filePath("imported.jpg");
        write(imported, "imported image");
        auto* image = new Image;
        image->setFilePath(mediaelch::FilePath(imported));
        model->addImage(image);

        REQUIRE(mediaelch::kodi::saveAlbumBooklet(album));

        CHECK(read(imported) == "imported image");
        CHECK(read(booklet.filePath("booklet04.jpg")) == "imported image");
        CHECK(read(booklet.filePath("notes.txt")) == "keep me");
    }

    SECTION("deleting all images removes only tracked booklet files")
    {
        for (auto* image : model->images()) {
            image->setDeletion(true);
        }

        REQUIRE(mediaelch::kodi::saveAlbumBooklet(album));

        CHECK(booklet.entryList({"*.jpg"}, QDir::Files).isEmpty());
        CHECK(read(booklet.filePath("notes.txt")) == "keep me");
    }
}
