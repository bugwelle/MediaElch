#pragma once

#include <QPushButton>

class ImageDialogConfiguration;

namespace mediaelch {
namespace ui {

enum class ButtonStyle
{
    Primary,
    Info,
    Danger,
    Success,
    Warning
};

void configureImageWidgets(QWidget& owner, ImageDialogConfiguration& config);

void setButtonStyle(QPushButton* button, ButtonStyle style);

} // namespace ui
} // namespace mediaelch
