#include "test/test_helpers.h"

#include "data/Image.h"
#include "model/ImageModel.h"

#include <QAbstractItemModelTester>
#include <QBuffer>
#include <QImage>
#include <memory>

TEST_CASE("ImageModel", "[model]")
{
    SECTION("passes Qt model checker (empty)")
    {
        auto model = std::make_unique<ImageModel>();
        auto tester = std::make_unique<QAbstractItemModelTester>(
            model.get(), QAbstractItemModelTester::FailureReportingMode::Fatal);
    }

    SECTION("empty model has zero rows")
    {
        ImageModel model;
        CHECK(model.rowCount() == 0);
    }

    SECTION("rowCount increases after adding an image")
    {
        // ImageModel takes Qt ownership via setParent(this) and deletes images in its destructor.
        ImageModel model;
        model.addImage(new Image);
        CHECK(model.rowCount() == 1);
    }

    SECTION("booklet cuts use the supplied center percentage")
    {
        QImage booklet(201, 40, QImage::Format_RGB32);
        booklet.fill(Qt::red);
        QByteArray bytes;
        QBuffer buffer(&bytes);
        REQUIRE(buffer.open(QIODevice::WriteOnly));
        REQUIRE(booklet.save(&buffer, "PNG"));
        buffer.close();

        ImageModel noGutter;
        ImageModel withGutter;
        for (ImageModel* model : {&noGutter, &withGutter}) {
            auto* image = new Image;
            image->setRawData(bytes);
            model->addImage(image);
            model->setHasChanged(false);
        }

        noGutter.cutImage(0, {0});
        withGutter.cutImage(0, {20});

        REQUIRE(noGutter.rowCount() == 2);
        REQUIRE(withGutter.rowCount() == 2);
        CHECK(QImage::fromData(noGutter.image(0)->rawData()).size() == QSize(100, 40));
        CHECK(QImage::fromData(noGutter.image(1)->rawData()).size() == QSize(101, 40));
        CHECK(QImage::fromData(withGutter.image(0)->rawData()).size() == QSize(80, 40));
        CHECK(QImage::fromData(withGutter.image(1)->rawData()).size() == QSize(81, 40));
        CHECK(noGutter.hasChanged());
        CHECK(withGutter.hasChanged());
    }
}
