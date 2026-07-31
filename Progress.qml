import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
Item {
    id:root
    property string text:"无任务"
    property real value:0
    RowLayout{
        anchors.fill: parent
        spacing: 12
        Label
        {
            Layout.fillWidth: true
            text: root.text
            color: "#94a3b8"
            font.pixelSize: 13
        }
        ProgressBar {
            Layout.fillWidth:true
            id: progressBar
            from: 0
            to: 1
            value:root.value

            background: Rectangle {
                implicitWidth: 200
                implicitHeight: 18
                color: "#1e293b"
                radius: 9
                border.color: "#334155"
                border.width: 1
            }

            contentItem: Item {
                implicitWidth: 200
                implicitHeight: 18
                Rectangle {
                    width: parent.width * progressBar.visualPosition
                    height: parent.height
                    radius: 9
                    color: "#3b82f6"
                }
            }

            Label {
                anchors.centerIn: parent
                text: Math.round(progressBar.value * 100) + "%"
                color: "#e0e0e0"
                font.pixelSize: 11
                font.bold: true
            }
        }
    }
    function setText(msg){
        root.text=msg
    }
    function setValue(value){
        root.value=value
    }
}
