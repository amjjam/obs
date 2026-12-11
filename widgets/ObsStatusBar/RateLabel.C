#include "RateLabel.H"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFontMetrics>
#include <QFormLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSpinBox>
#include <algorithm>
#include <cmath>
#include <limits>

RateLabel::RateLabel(QWidget *parent):QLabel(parent){
  setTextFormat(Qt::PlainText);
  setAlignment(Qt::AlignRight|Qt::AlignVCenter);
  setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Preferred);
  setCursor(Qt::PointingHandCursor);
  setFocusPolicy(Qt::StrongFocus);
  setToolTip(tr("Set the rate display precision and averaging"));
  updateText();
}

QSize RateLabel::sizeHint() const{
  auto hint=QLabel::sizeHint();
  const auto insets=contentsMargins();
  const int sampleWidth= fontMetrics().horizontalAdvance(
    titlePrefix() + QStringLiteral("888.88 s\u207B\u00B9"));
  //const int sampleWidth=fontMetrics().horizontalAdvance(QStringLiteral("888.88 s\u207B\u00B9"));
  const int reserve=sampleWidth+insets.left()+insets.right()+2*margin();
  hint.setWidth(std::max(hint.width(),reserve));
  return hint;
}

void RateLabel::setDecimals(int decimals){
  precision=std::max(0,decimals);
  updateText();
}

void RateLabel::setAveragingSamples(int samples){
  sampleCount=std::max(1,samples);
}

void RateLabel::setRate(float rate){
  if(std::isfinite(rate)){
    const double alpha=1.0/sampleCount;
    average=average?alpha*rate+(1-alpha)*(*average):rate;
  }else{
    average.reset();
  }
  updateText();
}

void RateLabel::mouseReleaseEvent(QMouseEvent *event){
  if(event->button()==Qt::LeftButton&&rect().contains(event->position().toPoint())){
    event->accept();
    showSettings();
    return;
  }
  QLabel::mouseReleaseEvent(event);
}

void RateLabel::keyPressEvent(QKeyEvent *event){
  if(event->key()==Qt::Key_Space||event->key()==Qt::Key_Return||event->key()==Qt::Key_Enter){
    event->accept();
    showSettings();
    return;
  }
  QLabel::keyPressEvent(event);
}

void RateLabel::showSettings(){
  auto *dialog=new QDialog(this);
  dialog->setWindowTitle(tr("Rate display"));
  dialog->setAttribute(Qt::WA_DeleteOnClose);
  auto *places=new QSpinBox(dialog);
  places->setRange(0,std::max(99,precision));
  places->setValue(precision);
  auto *samples=new QSpinBox(dialog);
  samples->setRange(1,std::numeric_limits<int>::max());
  samples->setValue(sampleCount);
  auto *buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,dialog);
  auto *layout=new QFormLayout(dialog);
  layout->setSizeConstraint(QLayout::SetFixedSize);
  layout->addRow(tr("&Decimal places"),places);
  layout->addRow(tr("&Samples to average"),samples);
  layout->addRow(buttons);

  connect(buttons,&QDialogButtonBox::accepted,dialog,&QDialog::accept);
  connect(buttons,&QDialogButtonBox::rejected,dialog,&QDialog::reject);
  connect(dialog,&QDialog::accepted,this,[this,places,samples]{
    setDecimals(places->value());
    setAveragingSamples(samples->value());
  });
  dialog->open();
}

void RateLabel::updateText(){
  const auto reading=average?QString::number(*average,'f',precision):QStringLiteral("\u2014");
  setText(titlePrefix()+reading+QStringLiteral(" s\u207B\u00B9"));
  //setText(reading+QStringLiteral(" s\u207B\u00B9"));
}

void RateLabel::setTitle(const QString &title){
  rateTitle=title;
  updateText();
}

QString RateLabel::titlePrefix() const{
  return rateTitle.isEmpty()?QString():rateTitle+QLatin1Char(' ');
}
