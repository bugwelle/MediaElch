#include "test/test_helpers.h"

#include "data/movie/Movie.h"
#include "model/MovieModel.h"
#include "settings/AdvancedSettingsXmlReader.h"
#include "settings/Settings.h"

#include <QAbstractItemModelTester>
#include <QColor>
#include <memory>

namespace {

class ModelSettings : public Settings
{
public:
    ModelSettings() : Settings(nullptr) {}
};

} // namespace

TEST_CASE("MovieModel", "[model][movie]")
{
    ModelSettings settings;
    settings.setTheme("light");
    MovieModelConfiguration config(settings);

    SECTION("passes Qt model checker with one item")
    {
        auto model = std::make_unique<MovieModel>(config);
        auto movie = std::make_unique<Movie>();
        model->addMovie(movie.get());
        auto tester = std::make_unique<QAbstractItemModelTester>(
            model.get(), QAbstractItemModelTester::FailureReportingMode::Fatal);
    }

    SECTION("empty model has zero rows")
    {
        MovieModel model{config};
        CHECK(model.rowCount() == 0);
    }

    SECTION("rowCount increases after adding a movie")
    {
        MovieModel model{config};
        Movie movie;
        model.addMovie(&movie);
        CHECK(model.rowCount() == 1);
    }

    SECTION("data() returns valid QVariant for first row")
    {
        MovieModel model{config};
        Movie movie;
        model.addMovie(&movie);
        const QVariant v = model.data(model.index(0, 0, QModelIndex()), Qt::DisplayRole);
        CHECK(v.isValid());
    }
    SECTION("label colors follow the injected settings and subsequent theme changes")
    {
        ModelSettings otherSettings;
        otherSettings.setTheme("dark");
        MovieModel model{config};
        MovieModel other{MovieModelConfiguration{otherSettings}};
        Movie movie;
        movie.setLabel(ColorLabel::Red);
        model.addMovie(&movie);
        other.addMovie(&movie);
        const QModelIndex index = model.index(0, 0, QModelIndex());
        const QModelIndex otherIndex = other.index(0, 0, QModelIndex());

        CHECK(model.data(index, Qt::BackgroundRole).value<QColor>() == QColor(252, 124, 126));
        CHECK(other.data(otherIndex, Qt::BackgroundRole).value<QColor>() == QColor(163, 49, 51));

        settings.setTheme("dark");

        CHECK(model.data(index, Qt::BackgroundRole).value<QColor>() == QColor(163, 49, 51));
        CHECK(other.data(otherIndex, Qt::BackgroundRole).value<QColor>() == QColor(163, 49, 51));
    }
}

TEST_CASE("Movie titles follow live article sorting preferences", "[model][movie][settings]")
{
    ModelSettings settings;
    *settings.advanced() = AdvancedSettingsXmlReader::loadFromXml(
        "<advancedsettings><sorttokens><token>The</token><token>Der</token></sorttokens></advancedsettings>")
                               .first;
    MovieModel model{MovieModelConfiguration{settings}};
    Movie movie;
    movie.setTitle("The Example");
    model.addMovie(&movie);

    settings.setIgnoreArticlesWhenSorting(true);

    CHECK(model.data(model.index(0, 0, {}), Qt::DisplayRole).toString() == "Example, The");
    CHECK(model.data(model.index(0, 0, {}), MovieModel::SortTitleRole).toString() == "Example, The");

    settings.setIgnoreArticlesWhenSorting(false);

    CHECK(model.data(model.index(0, 0, {}), Qt::DisplayRole).toString() == "The Example");
    CHECK(model.data(model.index(0, 0, {}), MovieModel::SortTitleRole).toString() == "The Example");
}
