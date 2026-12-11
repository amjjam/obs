#pragma once

#include <QLabel>
#include <optional>

class RateLabel : public QLabel{
  Q_OBJECT
  Q_PROPERTY(int decimals READ decimals WRITE setDecimals)
  Q_PROPERTY(int averagingSamples READ averagingSamples WRITE setAveragingSamples)
  Q_PROPERTY(QString title READ title WRITE setTitle)

public:
  explicit RateLabel(QWidget *parent=nullptr);

  int decimals() const{return precision;}
  void setDecimals(int decimals);
  int averagingSamples() const{return sampleCount;}
  void setAveragingSamples(int samples);

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override{return sizeHint();}
  QString title() const{return rateTitle;}

public slots:
  void setRate(float rate);
  void setTitle(const QString &title);

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;

private:
  void showSettings();
  void updateText();
  QString titlePrefix() const;

  QString rateTitle;
  int precision=2;
  int sampleCount=1;
  std::optional<double> average;
};
