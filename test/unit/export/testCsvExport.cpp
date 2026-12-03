#include "test/test_helpers.h"

#include "export/CsvExport.h"

#include "data/Actor.h"
#include "data/concert/Concert.h"
#include "data/music/Album.h"
#include "data/music/Artist.h"
#include "data/tv_show/TvShow.h"
#include "data/tv_show/TvShowEpisode.h"

#include <QString>
#include <QTextStream>

using namespace mediaelch;

TEST_CASE("CsvExport", "[export]")
{
    SECTION("writeHeader")
    {
        SECTION("separator: tab")
        {
            QString output;
            QTextStream stream(&output);
            CsvExport csv(stream);
            csv.setFieldsInOrder({"Title", "Year", "Rating"});
            csv.setSeparator("\t");

            csv.writeHeader();
            stream.flush();

            CHECK(output == "Title\tYear\tRating\n");
        }

        SECTION("separator: semicolon")
        {
            QString output;
            QTextStream stream(&output);
            CsvExport csv(stream);
            csv.setFieldsInOrder({"Title", "Year"});
            csv.setSeparator(";");

            csv.writeHeader();
            stream.flush();

            CHECK(output == "Title;Year\n");
        }
    }

    SECTION("addRow")
    {
        SECTION("writes values in field order")
        {
            QString output;
            QTextStream stream(&output);
            CsvExport csv(stream);
            csv.setFieldsInOrder({"Title", "Year"});
            csv.setSeparator(" ");

            csv.addRow({{"Year", "1979"}, {"Title", "Alien"}});
            stream.flush();

            CHECK(output == "Alien 1979\n");
        }

        SECTION("missing key writes empty value")
        {
            QString output;
            QTextStream stream(&output);
            CsvExport csv(stream);
            csv.setFieldsInOrder({"Title", "Year"});
            csv.setSeparator("\t");

            csv.addRow({{"Title", "Alien"}});
            stream.flush();

            CHECK(output == "Alien\t\n");
        }

        SECTION("separator inside value is replaced")
        {
            QString output;
            QTextStream stream(&output);
            CsvExport csv(stream);
            csv.setFieldsInOrder({"Title"});
            csv.setSeparator("\t");
            csv.setReplacement("#");

            csv.addRow({{"Title", "Movie\tWith\tTabs"}});
            stream.flush();

            CHECK(output == "Movie#With#Tabs\n");
        }
    }
}

TEST_CASE("CSV export removes formulas and keeps row boundaries", "[export][csv]")
{
    const auto value = GENERATE(
        QString("=1+1"), QString("+1"), QString("-1"), QString("@SUM(A1)"), QString("\tformula"), QString("\rformula"));

    QString output;
    QTextStream stream(&output);
    CsvExport csv(stream);
    csv.setFieldsInOrder({"value"});
    csv.setSeparator(";");
    csv.setReplacement(" ");

    csv.addRow({{"value", value}});
    stream.flush();

    QString escaped = value;
    escaped.replace("\r", "\\n");

    CHECK(output == "'" + escaped + "\n");
}

TEST_CASE("CSV export escapes newlines and custom separators", "[export][csv]")
{
    QString output;
    QTextStream stream(&output);
    CsvExport csv(stream);
    csv.setFieldsInOrder({"Title", "Overview"});
    csv.setSeparator(";");
    csv.setReplacement("|");

    csv.writeHeader();
    csv.addRow({{"Title", QString::fromUtf8("Été;冬")}, {"Overview", "first\r\nsecond\nthird"}});
    stream.flush();

    CHECK(output == QString::fromUtf8("Title;Overview\nÉté|冬;first\\nsecond\\nthird\n"));
}

TEST_CASE("Movie CSV exports metadata and multiple streams in selected order", "[export][csv]")
{
    Movie movie;
    movie.setTitle("Alien; Extended");
    movie.setReleased(QDate(1979, 5, 25));
    movie.setRuntime(std::chrono::minutes(117));

    Rating imdbRating;
    imdbRating.source = "imdb";
    imdbRating.rating = 8.5;
    imdbRating.voteCount = 100;
    movie.ratings().addRating(imdbRating);

    Rating personalRating;
    personalRating.source = "personal";
    personalRating.rating = 9;
    personalRating.voteCount = 1;
    movie.ratings().addRating(personalRating);

    Actor actor;
    actor.name = "Sigourney Weaver";
    actor.role = "Ripley";
    movie.addActor(actor);

    actor.name = "Tom Skerritt";
    actor.role.clear();
    movie.addActor(actor);

    auto* details = movie.streamDetails();
    details->setVideoDetail(StreamDetails::VideoDetails::Width, "1920");
    details->setAudioDetail(0, StreamDetails::AudioDetails::Language, "eng");
    details->setAudioDetail(1, StreamDetails::AudioDetails::Language, "deu");
    details->setSubtitleDetail(0, StreamDetails::SubtitleDetails::Language, "fra");

    QString output;
    QTextStream stream(&output);

    using F = CsvMovieExport::Field;
    CsvMovieExport csv(stream,
        {F::Title,
            F::Type,
            F::ReleaseDate,
            F::Runtime,
            F::Ratings,
            F::Actors,
            F::StreamDetails_Video_Width,
            F::StreamDetails_Audio_Language,
            F::StreamDetails_Subtitle_Language});
    csv.setSeparator(";");
    csv.setReplacement("|");

    int progress = 0;
    csv.exportMovies({&movie}, [&]() { ++progress; });
    stream.flush();

    CHECK(progress == 1);
    CHECK(output
          == "movie_title;type;movie_release_date;movie_runtime;movie_ratings;movie_actors;"
             "movie_streamdetails_video_width;movie_streamdetails_audio_languages;"
             "movie_streamdetails_subtitle_languages\n"
             "Alien| Extended;movie;1979-05-25;117;imdb: 8.5 (100 votes), personal: 9;"
             "Sigourney Weaver (Ripley), Tom Skerritt;1920;eng, deu;fra\n");
}

TEST_CASE("Movie CSV exports empty collections and missing optional metadata", "[export][csv]")
{
    QString output;
    QTextStream stream(&output);

    using F = CsvMovieExport::Field;
    CsvMovieExport csv(stream, {F::Title, F::ReleaseDate, F::Filenames, F::StreamDetails_Audio_Language});

    int progress = 0;

    SECTION("empty collection only writes the header")
    {
        csv.exportMovies({}, [&]() { ++progress; });
        stream.flush();

        CHECK(progress == 0);
        CHECK(output == "movie_title\tmovie_release_date\tmovie_filenames\tmovie_streamdetails_audio_languages\n");
    }

    SECTION("missing values remain empty across multiple rows")
    {
        Movie first;
        Movie second;
        first.setTitle("First");
        second.setTitle("Second");

        csv.exportMovies({&first, &second}, [&]() { ++progress; });
        stream.flush();

        CHECK(progress == 2);
        CHECK(output
              == "movie_title\tmovie_release_date\tmovie_filenames\tmovie_streamdetails_audio_languages\n"
                 "First\t\t\t\nSecond\t\t\t\n");
    }
}

TEST_CASE("TV show CSV exports dates and list metadata", "[export][csv]")
{
    TvShow show;
    show.setTitle("Example Show");
    show.setFirstAired(QDate(2020, 2, 3));
    show.setNetworks({"Network A", "Network B"});

    QString output;
    QTextStream stream(&output);

    using F = CsvTvShowExport::Field;
    CsvTvShowExport csv(stream, {F::Type, F::ShowTitle, F::ShowFirstAired, F::ShowNetwork});

    int progress = 0;
    csv.exportTvShows({&show}, [&]() { ++progress; });
    stream.flush();

    CHECK(progress == 1);
    CHECK(output
          == "type\tshow_title\tshow_first_aired\tshow_network\n"
             "tvshow\tExample Show\t2020-02-03\tNetwork A, Network B\n");
}

TEST_CASE("Episode CSV keeps dates, credits and actors in separate columns", "[export][csv]")
{
    TvShow show;
    show.setTitle("Example Show");

    TvShowEpisode episode;
    episode.setTitle("Pilot");
    episode.setSeason(SeasonNumber(1));
    episode.setEpisode(EpisodeNumber(2));
    episode.setFirstAired(QDate(2020, 2, 4));
    episode.setWriters({"Writer A", "Writer B"});
    episode.setDirectors({"Director"});

    Actor actor;
    actor.name = "Example Actor";
    actor.role = "Lead";
    episode.addActor(actor);
    show.addEpisode(&episode);

    TvShow emptyShow;

    QString output;
    QTextStream stream(&output);

    using F = CsvTvEpisodeExport::Field;
    CsvTvEpisodeExport csv(stream,
        {F::Type,
            F::ShowTitle,
            F::EpisodeTitle,
            F::EpisodeSeason,
            F::EpisodeNumber,
            F::EpisodeFirstAired,
            F::EpisodeWriters,
            F::EpisodeDirectors,
            F::EpisodeActors});

    int progress = 0;
    csv.exportEpisodes({&emptyShow, &show}, [&]() { ++progress; });
    stream.flush();

    CHECK(progress == 2); // Progress is per show, including shows without episodes.
    CHECK(output
          == "type\tshow_title\tepisode_title\tepisode_season\tepisode_number\tepisode_first_aired\t"
             "episode_writers\tepisode_directors\tepisode_actors\n"
             "episode\tExample Show\tPilot\t1\t2\t2020-02-04\tWriter A, Writer B\tDirector\t"
             "Example Actor (Lead)\n");
}

TEST_CASE("Concert CSV does not retain metadata from the previous concert", "[export][csv]")
{
    Concert first;
    first.setTitle("Live");
    first.setArtists({"Band A", "Band B"});

    Concert second;
    second.setTitle("Another concert");

    QString output;
    QTextStream stream(&output);

    using F = CsvConcertExport::Field;
    CsvConcertExport csv(stream, {F::Type, F::Title, F::Artist});

    int progress = 0;
    csv.exportConcerts({&first, &second}, [&]() { ++progress; });
    stream.flush();

    CHECK(progress == 2);
    CHECK(output
          == "type\tconcert_title\tconcert_artist\n"
             "concert\tLive\tBand A, Band B\nconcert\tAnother concert\t\n");
}

TEST_CASE("Music CSV exports artist and album metadata", "[export][csv]")
{
    Artist artist;
    artist.setName("Example Artist");
    artist.setGenres({"Rock", "Blues"});

    Album first;
    first.setTitle("First Album");
    first.setArtist("Album Artist");
    first.setYear(2001);

    Album second;
    second.setTitle("Second Album");
    second.setArtist("Various Artists");
    second.setYear(2002);

    artist.addAlbum(&first);
    artist.addAlbum(&second);

    Artist emptyArtist;
    emptyArtist.setName("No Albums");

    QString output;
    QTextStream stream(&output);

    int progress = 0;

    SECTION("artists")
    {
        using F = CsvArtistExport::Field;
        CsvArtistExport csv(stream, {F::Type, F::ArtistName, F::ArtistGenres});

        csv.exportArtists({&artist, &emptyArtist}, [&]() { ++progress; });
        stream.flush();

        CHECK(progress == 2);
        CHECK(output
              == "type\tartist_name\tartist_genres\nartist\tExample Artist\tRock, Blues\n"
                 "artist\tNo Albums\t\n");
    }

    SECTION("albums use their album artist and preserve parent artist")
    {
        using F = CsvAlbumExport::Field;
        CsvAlbumExport csv(stream, {F::Type, F::ArtistName, F::AlbumTitle, F::AlbumArtistName, F::AlbumYear});

        csv.exportAlbumsOfArtists({&emptyArtist, &artist}, [&]() { ++progress; });
        stream.flush();

        CHECK(progress == 2); // Progress is per artist, not per album.
        CHECK(output
              == "type\tartist_name\talbum_title\talbum_artist_name\talbum_year\n"
                 "album\tExample Artist\tFirst Album\tAlbum Artist\t2001\n"
                 "album\tExample Artist\tSecond Album\tVarious Artists\t2002\n");
    }
}
