#include "FringeTrackerGUI.H"

#include <QApplication>

int main(int argc, char *argv[])
{
  QApplication a(argc, argv);

  amjLog::Config config;
  config.source= "DataStreamerGUI";
  config.application= "DataStreamerGUI";
  config.fileEnabled= true;// Optional file output
  config.level= amjLog::Level::Debug;
  amjLog::configure(config);

  FringeTrackerGUI w;
  w.show();
  return a.exec();
}
