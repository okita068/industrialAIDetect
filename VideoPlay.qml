import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
Item {
    ColumnLayout{
    MediaPlayer {
        id: mediaPlayer
        autoPlay: false
        videoOutput: videoOutPut
    }
    VideoOutput {
        id:videoOutPut
        anchors.fill: parent
        fillMode: VideoOutput.PreserveAspectFit
    }
}
