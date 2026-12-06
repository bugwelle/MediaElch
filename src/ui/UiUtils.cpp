#include "ui/UiUtils.h"
#include "ui/small_widgets/ClosableImage.h"
#include "ui/small_widgets/ImageGallery.h"

#include <QString>
#include <QVariant>

namespace mediaelch {
namespace ui {

void configureImageWidgets(QWidget& owner, ImageDialogConfiguration& config)
{
    for (ClosableImage* image : owner.findChildren<ClosableImage*>()) {
        image->setImageConfiguration(config);
    }
    for (ImageGallery* gallery : owner.findChildren<ImageGallery*>()) {
        gallery->setImageConfiguration(config);
    }
}

void setButtonStyle(QPushButton* button, ButtonStyle style)
{
    switch (style) {
    case ButtonStyle::Danger: button->setProperty("buttonstyle", QStringLiteral("danger")); break;
    case ButtonStyle::Primary: button->setProperty("buttonstyle", QStringLiteral("primary")); break;
    case ButtonStyle::Info: button->setProperty("buttonstyle", QStringLiteral("info")); break;
    case ButtonStyle::Warning: button->setProperty("buttonstyle", QStringLiteral("warning")); break;
    case ButtonStyle::Success: button->setProperty("buttonstyle", QStringLiteral("success")); break;
    }
}

} // namespace ui
} // namespace mediaelch
