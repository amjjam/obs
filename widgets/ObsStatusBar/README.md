# ObsStatusBar

A Qt 6 status bar for obs applications. The upper row is an `amjQLog` widget.
The lower row contains `TimeDisplay`, an editable middle area, `RateLabel`, and
`ClientStatus`.

## Build the Qt Designer plugin

Place this directory at `obs/widgets/ObsStatusBar`. Build the plugin with the Qt
installation used by Qt Creator or standalone Designer.

```sh
cd obs/widgets/ObsStatusBar
mkdir -p build
(cd build && qmake6 ../ObsStatusBarDesigner.pro && make)
```

The plugin is placed in `ObsStatusBar/build/designer/` relative to the
directory containing this project, regardless of where you run qmake.
Close any existing Qt Creator window, then start it from the `ObsStatusBar/`
directory with the absolute path to the folder containing the plugin.

```sh
qtcreator -designer-pluginpath "$PWD/build/designer" "$PWD/examples/StatusBarExample.ui"
```

In Design mode, search the Widget Box for `ObsStatusBar` under **obs**.
For an ordinary `QWidget` form, drag it into the form and add it to the
form's layout. If the widget is missing, verify that the plugin path points to
the directory containing `libObsStatusBarDesigner.so`. An earlier build may
have put it in `designer/` or `build/designer/designer/`. Run the launch command with
`QT_DEBUG_PLUGINS=1` to see any dependency or Qt version errors.

The qmake files assume the amj headers and libraries are installed under
`/opt/amj`. Set `AMJ_PREFIX` if they are installed elsewhere. If your
installation links those libraries differently, set `OBS_STATUSBAR_LIBS` to
the linker flags from an existing obs application that uses these widgets.

## Use it in an application

Add an include for `ObsStatusBar.pri` to the application's qmake project,
using the relative path from that project's `.pro` file. Use C++17 or later.

For an existing `QMainWindow` form, use the `ObsStatusBar` element from
`examples/StatusBarExample.ui` in place of the existing `QStatusBar`
element. Keep the existing status bar's object name so the generated
`ui->statusbar` member retains its name. Copy the example's `customwidget`
entry into the form's `customwidgets` section. Reopen the form in Designer
and drop controls into the lower row, just before its horizontal spacer.
The horizontal layout and spacer are part of the form so Designer can
manage the controls and save them in the `.ui` file.

Select the status bar in the Object Inspector and clear `rateVisible` to
hide the rate and give the middle row more room. The label reserves enough
width for `888.88 s⁻¹` and displays a dash until it receives a finite value.
Click the rate label to set the decimal places and the averaging sample
count. The defaults are two decimals and one sample.

The first finite sample initializes the leaky-box average. With `N`
averaging samples, each update weights the new sample by `1/N` and the
previous average by `1 - 1/N`. Changing `N` applies the new weights to
subsequent readings. A nonfinite reading clears the average and displays
the dash.

After `ui->setupUi(this)`, connect and configure the child widgets as usual.

```cpp
auto *bar=ui->statusbar;
bar->messages()->setLocalLogger(amjLog::defaultLogger());
bar->rate()->setDecimals(1);
bar->rate()->setAveragingSamples(5);
bar->rate()->setRate(23.4f);
```

The bar also provides `timeDisplay()` and `clientStatus()`. Any existing
signals that publish rates can connect directly to `RateLabel::setRate`
when their argument type is numeric. Update the label on the GUI thread or
through a queued connection.

For a window assembled in C++, create the bar with
`auto *bar=new ObsStatusBar(this);` and install it with `setStatusBar(bar)`.
Use `addCenterWidget(widget)` for extra controls and
`setRateVisible(false)` to hide the rate at runtime.
