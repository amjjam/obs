#include "DataProcessorGUI.H"

#include <QApplication>

#include <amjLog.H>

int main(int argc, char *argv[]) {
  QApplication a(argc, argv);

  amjLog::Config config;
  config.source= "DataProcessorGUI";
  config.application= "DataProcessorGUI";
  config.fileEnabled= true;// Write logs in plain text format
  config.jsonEnabled= true;// Write logs in JSON format
  config.level= amjLog::Level::Debug;
  amjLog::configure(config);

  DataProcessorGUI w;
  w.show();
  return a.exec();
}
