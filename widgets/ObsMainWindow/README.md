# ObsMainWindow

`ObsMainWindow` is the common Qt main window for the OBS applications.
It provides the shared user interface, TCP client, packet sending and
receiving, application update timer, status bar, and local and remote
logging. Each application supplies its own Qt Designer form and implements
its own communication protocol.

Use `ObsWindow<Form>` for a GUI with a Qt Designer form. It derives from
`ObsMainWindow` and constructs and installs the application-specific form
automatically.

## 1. Building an application

Add `ObsMainWindow.pri` and `ObsStatusBar.pri` to the application's qmake
project. For example, if the application directory and the shared
`widgets` directory are siblings:

```qmake
QT += widgets
CONFIG += c++20

include(../widgets/ObsMainWindow/ObsMainWindow.pri)
include(../widgets/ObsStatusBar/ObsStatusBar.pri)

HEADERS += ExampleGUI.H
SOURCES += main.C ExampleGUI.C
FORMS += ExampleGUI.ui
```

Adjust the include paths to the actual locations of the two shared
directories. Keep the application's own protocol, widget, and library
dependencies in its project file.

`ObsMainWindow.pri` adds the shared header, source, and Designer form to
the build. `ObsStatusBar.pri` adds the status bar and rate label and
provides the necessary amj include paths and linker flags. The latter
defaults to `AMJ_PREFIX = /opt/amj`; set `AMJ_PREFIX` before the include
if the amj libraries are installed elsewhere. If needed,
`OBS_STATUSBAR_LIBS` can be supplied before including the status bar
project file to override its default linker flags.

The shared form is `ObsMainWindow.ui`. Do not copy it into each
application. Changes to the shared form affect all applications when
they are rebuilt.

## 2. Creating the application form

In Qt Designer, create a **Widget** form (top-level `QWidget`, not a
`QMainWindow`) with the desired class name, for example `ExampleGUI`.
Save it as `ExampleGUI.ui` and put its controls in layouts.

To convert a pre-existing main-window form:

1. Change the top-level widget from `QMainWindow` to `QWidget`. Preserve
   its form class, filename, and the names of the application's controls.
2. Place the existing application content in a layout on the new top-level
   widget. A zero-margin outer layout avoids double margins if the
   original central widget is retained.
3. Remove the old local status bar, server entry, and application polling
   controls. These are supplied by the shared window.
4. Move any application-specific main-window actions or controls that
   are still required into an appropriate part of the new GUI.
5. Set sensible size policies and minimum sizes. The shared window
   can grow to accommodate the derived form's layout.

The application form is set up on a separate child widget. Connect the
application's signals explicitly in the derived constructor; do not rely
on `on_objectName_signalName` auto-connections to the derived main window.

### Placing the shared server and timer controls

By default the server entry and update timer button appear in a
horizontal row above the application form. They can be moved into the
application form without creating new controls.

In Designer, add plain `QWidget` placeholders with these exact
**objectName** values:

| Object name | Control installed by ObsMainWindow |
|---|---|
| `serverEntryHost` | The shared `amjQCom::ServerEntry` |
| `updateTimerHost` | The shared update timer button |

Place each placeholder in the desired layout. Its position in that
layout determines the position of the actual control in the running
application. For example, insert `serverEntryHost` followed by
`updateTimerHost` into a horizontal layout.

A small minimum size can make a placeholder easier to select in
Designer. Leave its maximum size unconstrained and use a size policy
that allows it to accommodate the installed control. If the placeholder
already has a layout, the base adds the control to that layout; otherwise
it creates a zero-margin layout.

A missing placeholder leaves that control in its default location.
If both placeholders are present, the original shared row is hidden.
Do not add a second server entry or update timer button to the form.

### Optional Designer plugins

The running application does not need a Designer plugin to instantiate
the shared widgets. Plugins are useful to display and edit the actual
custom widgets in Designer rather than placeholders.

Build the `ObsStatusBar` and optional `amjQCom` Designer plugins with the
same Qt installation that runs Designer or Qt Creator. The server-entry
plugin is built from `amjQCom/designer/amjQComDesigner.pro`; it registers
`amjQCom::ServerEntry` under the **amjQCom** category. Its qmake variable
`DESIGNER_PLUGIN_DIR` can be set to an absolute shared plugin directory
(such as `obs/lib/designer`).

For example, set the plugin search path before starting Designer:

```sh
export QT_PLUGIN_PATH="/absolute/path/to/obs/lib:$QT_PLUGIN_PATH"
designer
```

Here the plugin libraries are in the `designer/` subdirectory of the
specified Qt plugin root. If custom widgets are missing, check the
plugin location, linked libraries, and Qt version; set
`QT_DEBUG_PLUGINS=1` when troubleshooting.

## 3. Defining the derived GUI

For a form named `ExampleGUI.ui` whose form class is `ExampleGUI`:

**ExampleGUI.H**

```cpp
#pragma once

#include "ObsMainWindow.H"
#include "ui_ExampleGUI.h"

class ExampleGUI : public ObsWindow<Ui::ExampleGUI>{
  Q_OBJECT

public:
  explicit ExampleGUI(QWidget *parent=nullptr);
  ~ExampleGUI() override;

private:
  void send_updaterequest();
  bool client_receive(amjCom::Packet &p) override;
};
```

**ExampleGUI.C**

```cpp
#include "ExampleGUI.H"
#include <amjLog.H>
#include <format>

ExampleGUI::ExampleGUI(QWidget *parent)
  :ObsWindow(QStringLiteral(":27013"),parent,1000){
  connect(this,&ObsMainWindow::updateRequested,
          this,&ExampleGUI::send_updaterequest);

  // Connect the application-specific widgets here.
}

ExampleGUI::~ExampleGUI(){
  closeClient();
}
```

The constructor arguments of `ObsWindow<Form>` are:

```cpp
ObsWindow(const QString &defaultServer,
          QWidget *parent=nullptr,
          int updateIntervalMs=1000);
```

- `defaultServer`: Default server address as understood by
  `amjQCom::ServerEntry` and amjCom (for example, `:27013`).
- `parent`: Optional Qt parent.
- `updateIntervalMs`: Initial application update interval in
  **milliseconds**. The default is 1000 ms. Use 0 to start with
  application updates disabled.

The template owns the generated `Ui::ExampleGUI` object and creates and
installs the application panel. Access its controls with the inherited
`ui->` member. Do not call `ui->setupUi(this)`, allocate another form
object, or delete `ui`.

For a GUI built entirely in C++, it is also possible to derive directly
from `ObsMainWindow`. Its protected constructor has a different
argument order:

```cpp
ObsMainWindow(const QString &defaultServer,int updateIntervalMs,
              QWidget *parent=nullptr);
```

Then create the application panel as a child widget and call the
protected `installPanel(panel)` once. Normally the `ObsWindow<Form>`
template is simpler.

## 4. Server connection and reconnection

The base owns the amjCom TCP client. Submitting a server address through
the shared server-entry widget causes the base to create and start the
client. The derived GUI does not need to own a client, connect it,
create its callbacks, or protect it using a separate client mutex.

The protected `server_updated(const QString &server)` function can
also be called on the GUI thread to select a server programmatically.
Normally the server-entry widget does this.

When a new client is created, the base replaces the previous client,
updates the remote logging communicator, and applies the current timer
settings. Callbacks from a replaced client are discarded, including
callbacks that were already queued for GUI-thread delivery.

Connection status, including changes in connection state, is displayed
automatically in the shared status bar. An application that also needs
to respond to connection state can connect to the inherited signal:

```cpp
connect(this,&ObsMainWindow::setclientstatus,this,
        [this](const amjCom::Status &status){
          // Application-specific handling of the connection state.
        });
```

Use this signal, for example, to refresh a recording panel or restore
application-specific state when the connection is re-established.
Do not create a second TCP client solely to obtain connection status.

## 5. Periodic application updates

The base owns the application update timer. The derived GUI decides
what request packet to send and how to handle the send result.

The timer is started when a client has been installed and updates are
enabled. It preserves the selected interval and enabled state when the
server is changed. The timer can still expire while a client is
temporarily disconnected; handle unsuccessful sends normally.

The timer button displays the current interval in seconds
(e.g., `T: 1.0 s`) or `T: off`. Click it to open the settings dialog:

- **Enable updates** enables or disables periodic application requests.
- **Interval** sets the period in seconds.
- **OK** applies the changes; **Cancel** leaves the previous settings.

The displayed precision in the button is limited; the tooltip and
settings dialog show the interval more precisely. Settings apply to
the current window, not to all applications. Log polling is independent
of the application update timer.

### Sending an update request

Connect the inherited `updateRequested()` signal in the derived
constructor, as shown in Section 3:

```cpp
connect(this,&ObsMainWindow::updateRequested,
        this,&ExampleGUI::send_updaterequest);
```

Implement the send function in exactly the same way as other application
send functions. This example uses the single-character DataProcessor
update request:

```cpp
void ExampleGUI::send_updaterequest(){
  amjCom::Packet p;
  write(p,'U');
  const auto r=send(p);
  if(r==SendResult::Queued)
    amjLog::debug("Send UpdateRequest");
  else
    amjLog::debug(std::format("Failed to send ({}) UpdateRequest",
                              SendResult2string(r)));
}
```

Each application must construct its own protocol-specific packet. For
example, a tracker may need to include configuration version numbers
in its update request. The base does not add any command bytes or send
a packet automatically in response to the timer.

`QTimer::timeout` is connected directly to
`ObsMainWindow::updateRequested()`. No intermediate `pollServer()`
function is needed. If a GUI does not need application polling, pass
zero for its initial update interval and/or leave the signal
unconnected.

For an existing application migrating to the new interface, remove the
old `writeUpdateRequest(amjCom::Packet &)` override and its declaration,
then connect `updateRequested()` to the new send function.

## 6. Sending packets

Use the inherited protected function `send(p)` for all packets sent
to the shared client. It provides a common client-access and
send-result interface.

The current interface returns a `SendResult`:

| Result | Meaning |
|---|---|
| `Queued` | The underlying communication layer accepted the packet for sending. |
| `NoClient` | No client has been created/installed. |
| `NotConnected` | A client exists, but is not connected. |
| `Failed` | The attempted send was unsuccessful. |

`Queued` does not mean the remote program received the packet or
successfully executed the requested operation. Use the application's
reply/status packets for confirmation where necessary.

For every application send function:

1. Construct a local `amjCom::Packet`.
2. Write the command identifier and serialize any payload according
   to the application protocol.
3. Call `send(p)` once.
4. Examine the returned `SendResult`. Log the packet (using the
   protocol formatter, if available), and take any application-specific
   action on failure.

Here is an example from DataProcessorGUI:

```cpp
void DataProcessorGUI::send_filestatusrequest(){
  amjCom::Packet p;
  write(p,'F');
  write(p,'U');
  FileStatusRequest c;
  c.write(p.write(c.size()));
  const auto r=send(p);
  if(r==SendResult::Queued)
    amjLog::debug(std::format("Send FileStatusRequest: {}",
                              dpf::format(c,1)));
  else {
    amjLog::debug(std::format("Failed to send ({}) FileStatusRequest: {}",
                              SendResult2string(r),dpf::format(c,1)));
    ui->fileRecordingPanel->communicationError();
  }
}
```

The command bytes and serialization above are specific to
DataProcessor, not part of the base-class protocol. The example
assumes the current matching DataProcessor protocol and formatter
headers are included.

Use debug-level logging for routine periodic requests and their send
results. A user-initiated command that fails may warrant a warning and
a visible indication in the GUI. Do not report a successful recording
or configuration change merely because its command was queued.

Do not lock the base's client mutex or access the underlying client
directly in the derived application. The inherited send function
encapsulates the client access.

## 7. Receiving packets

Override the following protected virtual function to receive and
interpret application-specific packets:

```cpp
bool client_receive(amjCom::Packet &p) override;
```

Always call the base implementation first, before reading any
application-specific command bytes:

```cpp
bool ExampleGUI::client_receive(amjCom::Packet &p){
  if(ObsMainWindow::client_receive(p))
    return true;

  // Read the application's command identifier and payload here.
  // Validate packet lengths before reading. Return true for a
  // recognized and handled packet.
  return false;
}
```

The base receiver passes the packet to the remote log widget, which
handles its own protocol (including the log replies). A return value
of `true` means the packet has already been handled and must not be
interpreted a second time. Return `false` from the derived receiver for
unrecognized/unhandled packets.

The derived receiver is called on the **GUI thread** by the base's
queued callback dispatch. Consequently, it can update its widgets
directly; an additional queued signal or `QMetaObject::invokeMethod`
is not required merely to move work onto the GUI thread. Use queued
signals when dealing with other worker threads, and keep expensive
processing out of the GUI thread.

The packet reference is only valid for the duration of the receive
call. If information is needed asynchronously, copy or decode the
required data into an independently owned object.

## 8. Status bar

The base supplies an `ObsStatusBar` with two rows:

- Upper row: local and remote log messages (`amjQLog`).
- Lower row: time display, application-specific middle area,
  rate display, and client connection status.

No status bar needs to be created in the derived form.

### Time and rate

The base connects the following signals to the shared status bar:

```cpp
void settime(amjTime time);
void setrate(float rate);
```

After decoding a status packet in the derived receiver, use:

```cpp
emit settime(t);
emit setrate(rate);
```

Here, `t` is the decoded `amjTime` and `rate` is the decoded
numeric rate. Rates are displayed in inverse seconds. The date is hidden by default and the
base initially sets the primary rate label to zero decimal places.

The display precision and smoothing can be configured at runtime
by clicking the rate display. The sample count controls the leaky-box
average; it is not an exact moving window. The first finite sample
initializes the average.

### Accessing and customizing the status bar

The inherited `statusBar()` returns a `QStatusBar *`. Since the shared
form installs an `ObsStatusBar`, use a cast to access its extra
functions. Include `ObsStatusBar.H` in the implementation file.

For example, in the derived constructor:

```cpp
auto *bar=static_cast<ObsStatusBar *>(statusBar());
bar->rate()->setDecimals(1);
bar->rate()->setAveragingSamples(5);
bar->timeDisplay()->setShowDate(true);
```

The following accessors and customization functions are provided by
`ObsStatusBar`:

| Function | Purpose |
|---|---|
| `messages()` | Access the `amjQLog` widget. |
| `timeDisplay()` | Access the shared time display. |
| `rate()` | Access the shared `RateLabel`. |
| `clientStatus()` | Access the client connection display. |
| `setRateVisible(bool)` | Show or hide the shared rate display. |
| `addCenterWidget(QWidget *)` | Add an application-specific status widget. |
| `contents()` | Access the current middle-area widget. |
| `setContents(QWidget *)` | Replace the middle-area widget. |
| `takeContents()` | Detach the middle-area widget and transfer ownership to the caller. |

Use `addCenterWidget()` to put individual application status widgets
into the available middle area. For example:

```cpp
auto *processorState=new QLabel("Stopped");
static_cast<ObsStatusBar *>(statusBar())->addCenterWidget(processorState);
```

Include `<QLabel>` when using this example. If the state will be
updated later, store the label pointer in a member of the derived
GUI instead of a local variable. The status bar layout takes ownership
of the installed widget. It can be placed alongside additional labels
or RateLabels added with the same function.

To build an entire custom middle-area layout, create a QWidget
with the desired layout and pass it to `setContents()`.
This transfers ownership and replaces (deletes) the previous middle
contents. Do not retain pointers to the deleted widgets.

## 9. Logging

The base installs `amjLog::defaultLogger()` as the local logger of the
status bar. It also attaches the log widget to the shared client and
handles remote log replies. The remote log communicator is updated
when the selected server changes. Remote log messages are polled
at a separate 1000 ms interval.

Configure the application's local logger in `main.C` before
constructing the GUI if program-specific naming, log files, or log
levels are desired:

```cpp
#include "ExampleGUI.H"
#include <QApplication>
#include <amjLog.H>

int main(int argc,char *argv[]){
  QApplication app(argc,argv);

  amjLog::Config config;
  config.source="ExampleGUI";
  config.application="ExampleGUI";
  config.fileEnabled=true;
  config.jsonEnabled=true;
  config.level=amjLog::Level::Debug;
  amjLog::configure(config);

  ExampleGUI window;
  window.show();
  return app.exec();
}
```

This configures logging for the GUI process, not the remote server.
Logging configuration is optional if the default logger settings
are sufficient. Each application should choose its own log level
and file settings.

Use the usual `amjLog::debug()`, `amjLog::info()`, and other log
functions throughout the derived GUI. No separate local log widget,
remote log client, or log reply handler is needed.

## 10. Shutdown and thread safety

Call `closeClient()` at the very beginning of the derived destructor:

```cpp
ExampleGUI::~ExampleGUI(){
  closeClient();
}
```

This is required even though the base destructor also calls
`closeClient()`. The derived destructor must stop client activity and
invalidate callback delivery before derived members and application
widgets begin to be destroyed. The base cleanup is a final safeguard.

The base stops its update timer, disconnects the server-entry signal,
detaches the remote log communicator, and releases its client. If
the derived GUI has its own timers, worker threads, or external
connections, it must shut those down as appropriate as well.

Create and operate the window, including its timer, widgets,
connection selection, and destruction, on the GUI thread. Client
callbacks are marshalled to that thread by the base.

## 11. Integration checklist

- [ ] Include both shared qmake project files and the application's own
      protocol/widget dependencies.
- [ ] Use a QWidget Designer form and derive from
      `ObsWindow<Ui::ApplicationGUI>`.
- [ ] Remove duplicate server, status bar, client, and update-timer code.
- [ ] Add the optional shared-control host widgets where desired.
- [ ] Configure amjLog before constructing the GUI if needed.
- [ ] Connect `updateRequested()` to an application send function.
- [ ] Use `send(p)` and handle its `SendResult` for outgoing packets.
- [ ] Call the base receiver first when overriding
      `client_receive(p)`.
- [ ] Publish time and rate using the inherited signals or customize
      the status bar using its accessors.
- [ ] Call `closeClient()` at the beginning of the derived destructor.

## Interface summary

| Inherited member | Use in the application |
|---|---|
| `ui` (ObsWindow template) | Access the derived Designer form. |
| `updateRequested()` | Connect to the application periodic send function. |
| `send(amjCom::Packet &)` | Send a packet; returns `SendResult`. |
| `client_receive(amjCom::Packet &)` | Override for application receives; call the base first. |
| `server_updated(const QString &)` | Select a server programmatically, if needed. |
| `setclientstatus(amjCom::Status)` | Observe client state; status bar is already connected. |
| `settime(amjTime)` | Publish a time to the shared status bar. |
| `setrate(float)` | Publish a rate to the shared status bar. |
| `statusBar()` | Access the shared ObsStatusBar (cast as needed). |
| `installPanel(QWidget *)` | Install the application widget; the ObsWindow template does this automatically. |
| `closeClient()` | Stop client and timer activity before derived destruction. |

This guide describes the signal-based update interface and the
`SendResult` return convention. Older versions of ObsMainWindow used
a virtual `writeUpdateRequest()` hook and a boolean return from
`send()`; those versions must be updated before following the
corresponding examples in this guide.
