#include "data/concert/Concert.h"
#include "model/ConcertModel.h"
#include "settings/Settings.h"
#include "test/test_helpers.h"
#include <QAbstractItemModelTester>
#include <memory>

namespace {
class ModelSettings : public Settings
{
public:
    ModelSettings() : Settings(nullptr) {}
};
} // namespace


TEST_CASE("ConcertModel", "[model][concert]")
{
    ModelSettings settings;
    mediaelch::TitleSortingConfiguration config(settings);

    SECTION("passes Qt model checker with one item")
    {
        auto model = std::make_unique<ConcertModel>(config);
        auto concert = std::make_unique<Concert>();
        model->addConcert(concert.get());
        auto tester = std::make_unique<QAbstractItemModelTester>(
            model.get(), QAbstractItemModelTester::FailureReportingMode::Fatal);
    }

    SECTION("empty model has zero rows")
    {
        ConcertModel model(config);
        CHECK(model.rowCount() == 0);
    }

    SECTION("rowCount increases after adding a concert")
    {
        ConcertModel model(config);
        Concert concert;
        model.addConcert(&concert);
        CHECK(model.rowCount() == 1);
    }

    SECTION("data() returns valid QVariant for first row")
    {
        ConcertModel model(config);
        Concert concert;
        model.addConcert(&concert);
        const QVariant v = model.data(model.index(0, 0, QModelIndex()), Qt::DisplayRole);
        CHECK(v.isValid());
    }
}
