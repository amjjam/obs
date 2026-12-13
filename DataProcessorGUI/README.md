# DataProcessor file recording

Choose **Counts** or **Frames**, enter the output path as seen by DataProcessor, and enter the number of frames to record. The default of `0` records until **Stop**. A relative path is interpreted by DataProcessor. For example, enter `/data/obs/run01.dat` if that is the path on the recording machine.

The panel polls every 0.1 s by default with one status request outstanding at a time. Change **Interval** while recording to control the polling rate. The panel keeps polling after **Stop** until the server reports completion or an error. **Recorded** retains the final count, including frames written before a write failure. Stop is also available after reopening the GUI or reconnecting.

## Add the widget

1. Copy `FileRecordingPanel.H`, `FileRecordingPanel.C`, and `FileRecordingPanel.pri` into `obs/DataProcessorGUI/widgets`.
2. Apply `DataProcessorFileProtocol.patch` with `git apply` from the directory containing `obs/`, or apply it with `git apply -p2` from the `obs/` checkout root. The patch adds the file status and status-request serializers while keeping the existing FileCommand format. If you already declared `FileStatus` locally, merge the declarations and use the same IDs in both programs.
3. Copy `DataProcessorDesigner.pro` and `DataProcessorDesignerPlugin.cpp` into `obs/DataProcessorGUI/designer`, or merge the `FileRecordingPanel` additions into your current copies. Rebuild and install the existing Designer plugin with your Qt 6 kit, then restart Designer.
4. In `DataProcessorGUI.pro`, add `include(widgets/FileRecordingPanel.pri)`. In Designer, replace the old file controls with **FileRecordingPanel** from **Data Processor** and set its object name to `fileRecordingPanel`. Remove any old GUI connections or status updates that referenced those controls.

The file protocol IDs are listed below. `0x06` is already used by `DATAPROCESSORSTATUS` in the shared header.

| Packet | ID | Direction |
| --- | --- | --- |
| `FILECOMMAND` | `0x05` | GUI to DataProcessor |
| `FILESTATUS` | `0x07` | DataProcessor to GUI |
| `FILESTATUSREQUEST` | `0x08` | GUI to DataProcessor |

## Connect DataProcessorGUI

Add `void fileStatusReceived(FileStatus);` to the GUI's signals. Add the following inside the constructor after the UI has been set up. The example uses an outer packet discriminator followed by the struct's own sync byte, matching the receive pattern that reads the discriminator before decoding the struct. If your existing `FILECOMMAND` sender already handles framing, use that sender for `FileRecordingPanel::command`.

```cpp
auto *panel=ui->fileRecordingPanel;
qRegisterMetaType<FileStatus>();
connect(this,&DataProcessorGUI::fileStatusReceived,
        panel,&FileRecordingPanel::status,Qt::QueuedConnection);

connect(panel,&FileRecordingPanel::command,this,[this,panel](FileCommand file){
  amjCom::Packet p;
  amjCom::write(p,uint8_t{FILECOMMAND});
  file.write(p.write(file.size()));
  if(!send(p))
    panel->communicationError();
});
connect(panel,&FileRecordingPanel::request,this,[this,panel]{
  auto request=panel->get_request();
  amjCom::Packet p;
  amjCom::write(p,uint8_t{FILESTATUSREQUEST});
  request.write(p.write(request.size()));
  if(!send(p))
    panel->communicationError();
});
connect(this,&ObsMainWindow::setclientstatus,panel,[panel](amjCom::Status connection){
  if(!connection)
    panel->communicationError();
});
```

Add this case to the existing `client_receive()` switch after the outer discriminator has been read. Keep the signature used by your copy of ObsMainWindow.

```cpp
case FILESTATUS: {
  FileStatus file;
  if(p.size()-static_cast<size_t>(p.pos())<file.size())
    return false;
  file.read(p.read(file.size()));
  emit fileStatusReceived(file);
  return true;
}
```

## Reply from DataProcessor

Use the existing file recorder to handle `FileCommand`. Start resets the count and opens the specified path. A positive limit finishes after that many successful writes. Stop closes the file and leaves phasor processing in its current state.

For each `FILESTATUSREQUEST`, send one `FileStatus` reply to the requesting session. Take the state and count together under the recorder's existing lock if the writer runs on another thread. Apply Start or Stop in command order relative to status requests. If the recorder stops asynchronously, keep reporting `Writing` until the file is closed and the final count is available.

| Recorder state | Status | Count |
| --- | --- | --- |
| Opening or writing | `FileStatus::Writing` | Current count |
| Finished at the limit or stopped by command | `FileStatus::Completed` | Final count |
| Open, write, or close failed | `FileStatus::Error` | Count of successful writes |

Retain the last terminal state and count for polling. Before the first recording, a Stop can report `Completed` with a count of zero. Under the packet framing shown above, the request handler can send its snapshot with the following code, where `file` is the recorder's `FileStatus` and `session` is the request's connection.

```cpp
amjCom::Packet reply;
amjCom::write(reply,uint8_t{FILESTATUS});
file.write(reply.write(file.size()));
session->send(reply);
```
