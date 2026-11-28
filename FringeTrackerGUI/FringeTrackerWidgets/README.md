# FringeTrackerWidgets

This qmake project builds a static widget library for FringeTrackerGUI and a
Qt Designer plugin. Both use the same panel implementations and Designer
forms. Each panel has its own editable form under `widgets/`. The public
widget classes are declared in `FringeTrackerPanels.H`.

| Panel | Controls |
|---|---|
| FringeTrackerCommandPanel | Start and Stop |
| PhasorsAveragePanel | Method, averaging length, stride |
| CalcPowerSpectrumPanel | FFT oversampling or DFT minimum, maximum, and step |
| PowerSpectrumAveragePanel | Method and averaging length |
| PowerSpectrumSmoothPanel | Method and width |
| AnalyzePowerSpectrumPanel | Peak width |
| DelayFilterPanel | Filter method, length, and stride when present in the protocol |
| StateMachinesPanel | Named baselines, per-baseline thresholds and Track checkboxes, shared timing and search controls |
| SnrSlidersPanel | Logarithmic found and lost SNR sliders for the selected baseline |
| OutputPanel | Maximum delay or no maximum, gain, stride |

## Build and load the Designer plugin

1. In Qt Creator, check **Help → About Qt Creator** for the Qt version and
   compiler that built Creator. Build the plugin with a compatible desktop
   Qt kit that includes the Qt 6 UiPlugin development module. For a
   distribution-provided Qt 6 kit on Debian or Ubuntu, install
   `qt6-tools-dev` if qmake reports an unknown `uiplugin` module.
   For a Qt Online Installer kit, check for the module in that Qt
   installation. The application kit can be different. Build the widget
   library with the application kit too if needed.
2. Unpack the project into `obs/FringeTrackerGUI/` and open
   `FringeTrackerWidgets/FringeTrackerWidgets.pro`. With this layout, qmake
   finds `FringeTrackerProtocol.H` in `obs/protocol/include`. If you move the
   project or the protocol header, you can set `FRINGETRACKER_PROTOCOL_DIR`
   in **Projects → Build Environment**. The project uses C++20.
3. Build the project. The static library is in the build directory's
   `widgets/` subdirectory and the plugin is in `designer/`.
4. Close Qt Creator and start a new instance with the Designer plugin
   search path set to the directory that directly contains the plugin
   binary (`libFringeTrackerDesigner.so` on Linux).

   ```sh
   qtcreator -designer-pluginpath "/path/to/widget-library-build/designer"
   ```

   This adds the directory for that Qt Creator session. You can put the
   same command in your launcher. Use `qtcreator -help` to check which
   options your version supports. The additive option requires Qt Creator
   built with Qt 6.7 or later. If your version lists only
   `-designer-qt-pluginpath`, use that with the same directory. It replaces
   Designer's default plugin search path for that session.
   With a form open in Design mode, check
   **Tools → Form Editor → About Qt Widgets Designer Plugins** if the
   **Fringe Tracker** group is absent from the Widget Box.
5. Drag panels from **Fringe Tracker** into `FringeTrackerGUI.ui` and lay them
   out with ordinary Designer layouts. Open the panel's individual `.ui`
   file to change its internal layout. Rebuild the plugin and restart Creator
   to see those layout changes in the main form.

Qt's [Designer plugin setup guide](https://doc.qt.io/qtcreator/adding-plugins.html)
covers plugin locations and Qt kit compatibility.

## Link the GUI

Remove the old standalone panel entries from the GUI's `SOURCES`, `HEADERS`,
and `FORMS` lists. In the GUI's `.pro` file, set the widget library's build
directory and include `LinkWidgets.pri`. This example uses
`obs/FringeTrackerGUI/build-FringeTrackerWidgets` as the build directory.

```qmake
FRINGETRACKER_WIDGETS_BUILD_DIR = $$clean_path($$PWD/../build-FringeTrackerWidgets)
include(../FringeTrackerWidgets/LinkWidgets.pri)
```

For existing promotions, change the header to `FringeTrackerPanels.H` and
keep the same class and object names. Replace any old panel header includes
in application code with `#include "FringeTrackerPanels.H"`.

The available protocol copy uses `PowerSpectrumSmoothingConfig`. If your
header names it `PowerSpectrumSmoothConfig`, set
`FRINGETRACKER_SMOOTH_CONFIG=PowerSpectrumSmoothConfig` in both build
environments (or in a shared qmake configuration). Use the same protocol
header when building the library and the GUI.

## Connect the panels

Each configuration panel provides `setConfig(cfg)`, `config()`, and
`configEdited()`. Load the tracker config before enabling edits.
`setConfig()` never emits `configEdited()`.

- Typed numbers emit when Enter is pressed or the field loses focus, if
  the value changed.
- Spin-box arrow buttons and Up or Down keys emit immediately when they
  change the value.
- Dropdown and checkbox changes emit immediately. A DFT range with the
  minimum above the maximum shows an inline message and emits once the
  range is valid again.

The main window can read the updated struct and send it using its existing
packet code. The panel keeps any `version` field in the struct it received
and works without the field if it is removed from the protocol.
The calculation panel starts in DFT mode and reads its numeric defaults from
its Designer form. The smoothing panel starts in Gaussian mode and uses the
width from its Designer form (20 µm). It also uses that width if the operator
enables smoothing while the current width is zero.

```cpp
auto *panel=ui->phasorsAveragePanel;
connect(panel,&PhasorsAveragePanel::configEdited,this,[this,panel]{
  sendPhasorsAverageConfig(panel->config());
});
```

Start and Stop store the command and emit `FringeTrackerCommandPanel::configEdited()`.
Read the full `FringeTrackerCommand` with `config()`. `setConfig()` stores a
command silently. For existing callers, each click also emits
`commandRequested(FringeTrackerCommand::CommandType)`. Connect only one signal
to the command packet sender.

The Output panel's **No maximum delay** option represents positive infinity in
`OutputConfig::Max`.

### Baseline names and SNR sliders

Pass the decoded `BaselineNameConfig` to
`StateMachinesPanel::setBaselineNameConfig()` from the GUI thread. The table
starts empty. Each name packet sets the row count, order, and names. It also
resets the row thresholds to SNR found 10.00 and SNR lost 5.00, checks every
Track box, and restores the shared T found and T lost defaults of 3 and 10.
The reset is silent. Pass later `StateMachinesConfig` messages to
`setConfig()` to refresh the displayed values. The panel accepts a config
with the same baseline count and checks the phasor version when that struct
has a `version` member. If a received config has different timing values for
different baselines, the first baseline supplies the two shared controls.
`config()` writes the shared values into every baseline.

Track edits emit `configEdited()` like the other controls. Each baseline's
`track` field in `config()` is 0 for hold and 1 for track. A received config
restores the checkboxes without emitting an edit. Build the GUI and tracker
with the updated protocol, which writes one Track byte per baseline
immediately before the shared stride.

Place `SnrSlidersPanel` separately in Designer and connect it to the table:

```cpp
auto *state=ui->stateMachinesPanel;
auto *sliders=ui->snrSlidersPanel;
connect(state,&StateMachinesPanel::selectedSnrChanged,
        sliders,&SnrSlidersPanel::setSelectedBaseline);
connect(sliders,&SnrSlidersPanel::snrFoundEdited,
        state,&StateMachinesPanel::setSelectedSnrFound);
connect(sliders,&SnrSlidersPanel::snrLostEdited,
        state,&StateMachinesPanel::setSelectedSnrLost);
connect(sliders,&SnrSlidersPanel::mouseEditActiveChanged,
        state,&StateMachinesPanel::setSnrMouseEditActive);
state->publishSelectedSnr();
```

The radio button chooses the baseline for both sliders. Both sliders start
at logarithmic endpoints 1 and 100. The **…** button lets you set a shared
minimum and maximum for the current session. Changing the endpoints
repositions the handles while preserving the baseline thresholds.
The table enforces found SNR above lost SNR when
you edit either threshold. Mouse clicks and drags update the selected row
live and emit one `configEdited()` on release if a value changed. Keyboard
and wheel adjustments emit as they change the table. Typed edits emit on
Enter or focus loss, and spin-box arrows emit when they change an entry.
Selecting a baseline or loading tracker settings refreshes the sliders silently.
