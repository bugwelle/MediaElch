#pragma once

#include <QLocale>
#include <QTableWidgetItem>

class MyTableWidgetItem : public QTableWidgetItem
{
public:
    explicit MyTableWidgetItem(QString text);
    MyTableWidgetItem(QString text, double number);
    explicit MyTableWidgetItem(double number);
    MyTableWidgetItem(double size, QLocale locale);

    QVariant data(int role) const;
    virtual bool operator<(const QTableWidgetItem& other) const;

private:
    bool m_isSize;
    QLocale m_locale;

    const int m_dataRole = 1000;
};
