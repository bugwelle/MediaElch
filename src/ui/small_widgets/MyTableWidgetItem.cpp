#include "MyTableWidgetItem.h"

#include "globals/Helper.h"

MyTableWidgetItem::MyTableWidgetItem(QString text) : QTableWidgetItem(text), m_isSize{false}
{
}

MyTableWidgetItem::MyTableWidgetItem(QString text, double number) : QTableWidgetItem(text), m_isSize{false}
{
    setData(m_dataRole, number);
    setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

MyTableWidgetItem::MyTableWidgetItem(double number) : QTableWidgetItem(QString::number(number)), m_isSize{false}
{
    setData(m_dataRole, number);
    setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
}

QVariant MyTableWidgetItem::data(int role) const
{
    const double fileSizeByte = QTableWidgetItem::data(Qt::DisplayRole).toDouble();

    if (role == Qt::DisplayRole && m_isSize) {
        QString decimalSize = helper::formatFileSize(fileSizeByte, m_locale);
        return decimalSize;
    }

    if (role == Qt::ToolTipRole && m_isSize) {
        QString binarySize = helper::formatFileSizeBinary(fileSizeByte, m_locale);
        return binarySize;
    }

    return QTableWidgetItem::data(role);
}

bool MyTableWidgetItem::operator<(const QTableWidgetItem& other) const
{
    if (!data(m_dataRole).toString().isEmpty()) {
        return data(m_dataRole).toDouble() < other.data(m_dataRole).toDouble();
    }

    return data(Qt::DisplayRole).toString() < other.data(Qt::DisplayRole).toString();
}

MyTableWidgetItem::MyTableWidgetItem(double size, QLocale locale) : MyTableWidgetItem(size)
{
    m_isSize = true;
    m_locale = locale;
}
