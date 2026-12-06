#include "SupportDialog.h"
#include "settings/ApplicationUiConfiguration.h"
#include "ui_SupportDialog.h"


SupportDialog::SupportDialog(mediaelch::ApplicationUiConfiguration& config, QWidget* parent) :
    QDialog(parent), m_config{config}, ui(new Ui::SupportDialog)
{
    ui->setupUi(this);
#ifdef Q_OS_MACOS
    setWindowFlags((windowFlags() & ~Qt::WindowType_Mask) | Qt::Sheet);
#else
    setWindowFlags((windowFlags() & ~Qt::WindowType_Mask) | Qt::Dialog);
#endif

    connect(ui->btnAlreadyDonated, &QAbstractButton::clicked, this, &SupportDialog::onAlreadyDonated);
}

SupportDialog::~SupportDialog()
{
    delete ui;
}

void SupportDialog::onAlreadyDonated()
{
    m_config.setDonated(true);
    accept();
}
