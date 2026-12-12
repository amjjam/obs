#include "StateLabel.H"
#include <QFontMetrics>

StateLabel::StateLabel(QWidget *parent): QLabel(parent) {
  setAlignment(Qt::AlignCenter);
  setTextFormat(Qt::PlainText);
  setState(QStringLiteral("—"));
}

void StateLabel::reserveWidth(const QStringList &states) {
  const auto fm= fontMetrics();
  int w= fm.horizontalAdvance(QStringLiteral("—"));
  for(const auto &s: states)
    w= qMax(w, fm.horizontalAdvance(s));
  setFixedWidth(w+14);
}

void StateLabel::setState(const QString &state,
                         const QColor &background,
                         const QColor &foreground) {
  QString style= "border-left: 1px solid palette(mid);"
                 "border-right: 1px solid palette(mid);"
                 "padding: 0px 6px;";
  if(background.isValid())
    style+= QString("background-color: %1; color: %2;")
      .arg(background.name(), foreground.name());
  if(styleSheet()!=style)
    setStyleSheet(style);
  if(text()!=state)
    setText(state);
}
