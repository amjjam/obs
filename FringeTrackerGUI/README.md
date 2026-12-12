# FringeTrackerGUI

FringeTrackerGUI is the Qt Widgets application for configuring and controlling
FringeTracker. The application and its Qt Designer plugin compile the same
panel sources, using a shared qmake include file. A separate static widget
library is no longer required.

## Directory structure

```text
obs/
├── protocol/
│   ├── include/
│   └── src/
├── FringeTrackerGUI/
│   ├── main.C
│   ├── FringeTrackerGUI.C
│   ├── FringeTrackerGUI.H
│   ├── FringeTrackerGUI.pro
│   ├── FringeTrackerGUI.ui
│   ├── widgets/
│   │   ├── FringeTrackerPanels.C
│   │   ├── FringeTrackerPanels.H
│   │   ├── Panels.pri
│   │   ├── Protocol.pri
│   │   └── *.ui
│   └── designer/
│       ├── FringeTrackerDesigner.pro
│       └── FringeTrackerDesignerPlugin.cpp
└── lib/
    └── designer/
        └── libFringeTrackerDesigner.so
```

The main application form is `FringeTrackerGUI.ui`. Each panel has its own
editable form under `widgets/`, with its C++ implementation and public class
declaration in `FringeTrackerPanels.C` and `FringeTrackerPanels.H`.

## Panels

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

## Build the application

The project uses Qt 6, qmake, and C++20. From the `obs` directory, build the
application in a fresh shadow build directory:

```bash
cd FringeTrackerGUI
mkdir -p build-test
cd build-test
qmake6 ../FringeTrackerGUI.pro
make -j4
```

The default installation prefix is `/opt/obs`. Run `make install` if you want
to install the application in the configured prefix's `bin/` directory.
The application project accepts the existing qmake overrides `prefix`,
`INC`, and `LIB` for installation and dependencies.

## Build and install the Designer plugin

Build the plugin with a Qt 6 desktop kit compatible with the Qt version and
compiler used to build Qt Creator (see **Help → About Qt Creator**). The kit
must include Qt's UiPlugin development module. For a distribution-provided
Qt 6 kit on Debian or Ubuntu, `qt6-tools-dev` may be needed if qmake reports
an unknown `uiplugin` module.

From the `obs` directory:

```bash
cd FringeTrackerGUI/designer
mkdir -p build-test
cd build-test
qmake6 ../FringeTrackerDesigner.pro
make -j4
make install
```

The plugin is installed in `obs/lib/designer/`, alongside the other OBS
Designer plugins. Its Linux filename is `libFringeTrackerDesigner.so`.

## Open the project in Qt Creator

Close any existing Qt Creator instance first. From the
`obs/FringeTrackerGUI` directory, run:

```bash
qtcreator -designer-pluginpath ../lib/designer FringeTrackerGUI.pro
```

This is the Designer plugin path, not the application library path.
Open `FringeTrackerGUI.ui` in Design mode. The panels should appear in the
**Fringe Tracker** group in the Widget Box. If necessary, check
**Tools → Form Editor → About Qt Widgets Designer Plugins** with a form
open in Design mode.

Drag panels into the main form and arrange them using ordinary Designer
layouts. Open an individual panel's `.ui` file to change its internal
layout. After changing a panel, rebuild both the application and the
Designer plugin, reinstall the plugin, and restart Qt Creator.

Use fresh shadow build directories after moving files or changing qmake
project definitions. A Makefile from the old nested directory structure can
contain invalid dependencies on generated `ui_*.h` or moc files.

## Shared widget build definitions

Both the application and the Designer plugin include `widgets/Panels.pri`:

- `FringeTrackerGUI.pro` includes `widgets/Panels.pri`.
- `designer/FringeTrackerDesigner.pro` includes `../widgets/Panels.pri`.

The include file supplies the panel sources, headers, Designer forms, and
include path. It includes `Protocol.pri` to configure access to the
FringeTracker protocol headers. No separate widget-library build or
`LinkWidgets.pri` is needed.

By default, qmake finds `FringeTrackerProtocol.H` in
`obs/protocol/include/`. Use `FRINGETRACKER_PROTOCOL_DIR` in the qmake
configuration or build environment to override this location if needed.

If the protocol names the smoothing configuration
`PowerSpectrumSmoothConfig` instead of `PowerSpectrumSmoothingConfig`, set
`FRINGETRACKER_SMOOTH_CONFIG=PowerSpectrumSmoothConfig` in both build
environments. The application and Designer plugin must use consistent
protocol definitions.

For existing custom widget promotions, use `FringeTrackerPanels.H` as the
header, keeping the same class and object names.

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
Pass later `StateMachinesConfig` messages to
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
