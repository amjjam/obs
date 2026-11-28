#include "FringeTrackerGUI.H"

#include <QApplication>

int main(int argc, char *argv[])
{
  QApplication a(argc, argv);
  FringeTrackerGUI w;
  w.show();
  return a.exec();
}
