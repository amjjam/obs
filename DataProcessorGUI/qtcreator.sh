#!/bin/bash

#qtcreator -designer-pluginpath "$PWD/../widgets/ObsStatusBar/build/designer" DataProcessorGUI.pro#!/bin/bash

cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1
export LD_LIBRARY_PATH="/opt/amj/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$PWD/../widgets/ObsStatusBar/build${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"
export QT_PLUGIN_PATH="$PWD/../lib/${QT_PLUGIN_PATH:+:$QT_PLUGIN_PATH}"

exec qtcreator "$PWD/DataProcessorGUI.pro"
