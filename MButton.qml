import QtQuick

Item {
    id:root
    property string buttonText
    width: rec.width
    height: rec.height
    signal clicked()
    //property var clickedFunction: function(){}
    Rectangle{
        id:rec
        width: name.implicitWidth+28
        height: name.implicitHeight+16
        radius: 8
        color: mouseArea.containsMouse ? (mouseArea.pressed ? "#1a6fa0" : "#2196c9") : "#1c80ab"
        border.color: "#2bb5e0"
        border.width: mouseArea.containsMouse ? 1.5 : 0
        Behavior on color { ColorAnimation { duration: 150 } }
        Text {
            id: name
            color: "#ffffff"
            text: buttonText
            font.pixelSize: 14
            font.styleName: "Bold"
            anchors.centerIn: parent
        }
        MouseArea{
            id: mouseArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked:
                root.clicked();
        }
    }
}
