#include "test/test_helpers.h"

#include "data/concert/Concert.h"
#include "data/movie/Movie.h"
#include "data/tv_show/TvShow.h"
#include "renamer/ConcertRenamer.h"
#include "renamer/EpisodeRenamer.h"
#include "renamer/MovieRenamer.h"
#include "renamer/RenamerUtils.h"

#include <QDir>
#include <QTemporaryDir>

/// Ensure that we can access all data/conditions that are provided as placeholders.
/// This should catch cases where we access nullptr, etc.
void loadDataForAllPlaceholders(mediaelch::RenamerPlaceholders& placeholderProvider, mediaelch::RenamerData& data)
{
    for (const auto& placeholder : placeholderProvider.placeholders()) {
        const bool val = data.passesCondition(placeholder.name);
        Q_UNUSED(val);
        CHECK(true);
    }
}

TEST_CASE("TvShow Renamer works", "[renamer][tv_show]")
{
    mediaelch::TvShowRenamerPlaceholders placeholders;

    SECTION("Handles empty tv shows")
    {
        TvShow show;
        mediaelch::TvShowRenamerData data{show};
        loadDataForAllPlaceholders(placeholders, data);
    }
}

TEST_CASE("Episode Renamer works", "[renamer][episode]")
{
    mediaelch::EpisodeRenamerPlaceholders placeholders;

    SECTION("Handles empty episodes")
    {
        TvShowEpisode episode;
        mediaelch::EpisodeRenamerData data{episode};
        loadDataForAllPlaceholders(placeholders, data);
    }
}

TEST_CASE("Movie Renamer works", "[renamer][movie]")
{
    mediaelch::MovieRenamerPlaceholders placeholders;

    SECTION("Handles empty movies")
    {
        Movie movie;
        mediaelch::MovieRenamerData data{movie};
        loadDataForAllPlaceholders(placeholders, data);
    }
}

TEST_CASE("Concert Renamer works", "[renamer][concert]")
{
    mediaelch::ConcertRenamerPlaceholders placeholders;

    SECTION("Handles empty concerts")
    {
        Concert concert;
        mediaelch::ConcertRenamerData data{concert};
        loadDataForAllPlaceholders(placeholders, data);
    }
}

TEST_CASE("uniqueDirectoryName avoids existing directories", "[renamer][utils]")
{
    QTemporaryDir tmp;
    REQUIRE(tmp.isValid());
    QDir dir(tmp.path());

    SECTION("returns the desired name when it is free")
    {
        CHECK(mediaelch::uniqueDirectoryName(dir, "Movie (2024)") == "Movie (2024)");
    }

    SECTION("appends a counter to the desired name, never to an already-suffixed result")
    {
        REQUIRE(dir.mkdir("Movie"));
        CHECK(mediaelch::uniqueDirectoryName(dir, "Movie") == "Movie 1");

        REQUIRE(dir.mkdir("Movie 1"));
        CHECK(mediaelch::uniqueDirectoryName(dir, "Movie") == "Movie 2");

        REQUIRE(dir.mkdir("Movie 2"));
        CHECK(mediaelch::uniqueDirectoryName(dir, "Movie") == "Movie 3");
    }
}

TEST_CASE("Renamer templates validate syntax and supported placeholder roles", "[renamer][validation]")
{
    mediaelch::MovieRenamerPlaceholders placeholders;

    SECTION("accepts literal text and supported values and conditions")
    {
        const QString pattern = GENERATE("",
            "A movie (2024) [1080p]",
            "<title>.<extension>",
            "{imdbId}<imdbId>{/imdbId}",
            "{bluray}{imdbId}<title>{/imdbId}{/bluray}");
        CAPTURE(pattern);

        CHECK(placeholders.validate(pattern).isValid());
    }

    SECTION("rejects malformed or unknown placeholders and unsupported roles")
    {
        const QString pattern = GENERATE("<titel>",
            "{unknown}text{/unknown}",
            "<bluray>",
            "{title}text{/title}",
            "{imdbId}text",
            "{/imdbId}",
            "{imdbId}text{/tmdbId}",
            "<title",
            "<>");
        CAPTURE(pattern);

        const auto result = placeholders.validate(pattern);

        REQUIRE(result.hasError());
        for (const auto& error : result.errors) {
            CHECK_FALSE(error.id.isEmpty());
            CHECK_FALSE(error.message.isEmpty());
            CHECK_FALSE(error.message.contains("%1"));
        }
    }

    SECTION("validates every advertised placeholder for each media type")
    {
        mediaelch::ConcertRenamerPlaceholders concert;
        mediaelch::EpisodeRenamerPlaceholders episode;
        mediaelch::TvShowRenamerPlaceholders show;
        for (auto* provider : {static_cast<mediaelch::RenamerPlaceholders*>(&placeholders),
                 static_cast<mediaelch::RenamerPlaceholders*>(&concert),
                 static_cast<mediaelch::RenamerPlaceholders*>(&episode),
                 static_cast<mediaelch::RenamerPlaceholders*>(&show)}) {
            for (const auto& placeholder : provider->placeholders()) {
                CAPTURE(placeholder.name);
                CHECK(provider->validate(placeholder.placeholderText()).isValid());
            }
        }
    }
}
