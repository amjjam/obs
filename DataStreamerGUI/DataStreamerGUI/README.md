# DataStreamerGUI

This is a Qt Widgets `QMainWindow` controlled by an editable Qt Designer `.ui` file.

Open `DataStreamerGUI.pro` in Qt Creator to load the complete qmake project.

## What is implemented

- Two vertically stacked lists showing full paths.
- Multi-file Add dialogs and removal of multiple selected rows.
- Radio-button selection of the list to stream.
- Optional floating-point interval override in milliseconds.
- Start, Stop, and automatic one-second Statistics Request packets.
- Statistics Reply parsing and a frame-rate status-bar display.
- A connection-description `QLineEdit`.
- Runtime insertion of a clock widget and an amjCom connection-status widget into the Designer-created status bar.

## Integrating amjCom

The GUI accepts a packet-sending callback, so it does not need to know the concrete type of your amjCom TCP object:

```cpp
auto *window=new DataStreamerGUI(
  [amjcom](amjCom::Packet& packet){amjcom->send(packet);},
  connectionStatusWidget,
  clockWidget);
```

The supplied `main.C` uses an empty sender so the project has a conventional application entry point. Replace that construction with the example above when connecting the real amjCom object, clock widget, and connection-status widget.

Connect `connectionDescriptionEdited` to the code that applies a new connection description:

```cpp
connect(window,&DataStreamerGUI::connectionDescriptionEdited,
        amjcom,[amjcom](const QString& text){
          // Replace with the actual amjCom method that applies the description.
          amjcom->setDescription(text.toStdString());
        });
```

Pass received packets to:

```cpp
window->processPacket(packet);
```

If your amjCom receive handler already decodes the Statistics Reply, it can instead call:

```cpp
window->setFrameRate(rate);
```

`DataStreamerGUI.C` assumes that `amjCom::Packet`:

1. is declared by `<amjCom/Packet.H>`;
2. has a default constructor; and
3. serializes the listed scalar/string types with `<<` and `>>`.

Those assumptions are confined to the include and the four packet-building/parsing methods, so they are easy to adjust after comparing this template with the actual amjCom header.

## Packet layout

All command values are `std::uint32_t`.

| Packet | Fields in order |
| --- | --- |
| Start | command, override flag, interval in ms (`float`; zero when not overridden), file count, UTF-8-compatible `std::string` paths |
| Stop | command |
| Statistics Request | command |
| Statistics Reply | command, measured rate (`float`, frames/s) |

The command values are defined in `DataStreamerProtocol.H` so the same header can be included by DataStreamer.

## Build-system notes

The supplied qmake project is the simplest route:

```sh
qmake DataStreamerGUI.pro
make
```

If amjCom is not in the compiler's normal search paths, edit the commented `INCLUDEPATH` and `LIBS` lines at the bottom of `DataStreamerGUI.pro`.

For CMake instead, enable Qt's automatic UI generation and add all three GUI files to the target:

```cmake
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)

target_sources(your_target PRIVATE
  DataStreamerGUI.C
  DataStreamerGUI.H
  DataStreamerGUI.ui
  DataStreamerProtocol.H)

target_link_libraries(your_target PRIVATE Qt6::Widgets) # or Qt5::Widgets
```

Open `DataStreamerGUI.ui` in Qt Creator's Design mode to edit the layout. The custom clock and connection-status widgets are added in C++ because they are permanent widgets inside `QStatusBar`; all other controls remain directly editable in Designer.
