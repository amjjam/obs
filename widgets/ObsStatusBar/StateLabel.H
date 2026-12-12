#pragma once

#include <QLabel>
#include <QColor>
#include <QStringList>

class StateLabel: public QLabel {
public:
  explicit StateLabel(QWidget *parent=nullptr);
  void reserveWidth(const QStringList &states);
  void setState(const QString &state,
                const QColor &background=QColor(),
                const QColor &foreground=Qt::black);
};
