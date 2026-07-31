import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    id:root
    property string message:""
    anchors.margins: 0
    ColumnLayout{
        anchors.fill: parent
        RowLayout{
            Layout.fillWidth: true
            Text {
                id: name
                Layout.fillWidth: true
                text: "终端输出"
                font.pixelSize: 16
                font.styleName: "Bold"
                color: "#94a3b8"
            }

            MButton{
                buttonText: "清除"
                onClicked:
                    information.clear();
            }
        }
        Rectangle{
            color: "#0f172a"
            radius: 8
            border.color: "#334155"
            border.width: 1
            Layout.fillHeight: true
            Layout.fillWidth: true

            ScrollView {
                id: scrollView
                anchors.fill: parent

                // ✅ 关键1：始终显示滚动条（日志窗口推荐）
                ScrollBar.vertical.policy: ScrollBar.AlwaysOn

                // ✅ 关键2：适配深色主题
                background: Rectangle { color: "black"; radius: 8 }

                TextEdit {
                    id: information
                    width: scrollView.availableWidth  // ← 自动减去滚动条宽度！
                    readOnly: true
                    selectByMouse: true
                    textFormat: Text.RichText
                    font.family: "Arial"
                    font.pixelSize: 14
                    color: "#a3e635"
                    wrapMode: TextEdit.Wrap
                    font.styleName: "Bold"
                    text: ""

                    // ✅ 关键3：自动滚动到底部（ScrollView 内同样有效）
                    onTextChanged: {
                        if (scrollView.contentY + scrollView.height >= scrollView.contentHeight - 10) {
                            scrollView.contentY = scrollView.contentHeight - scrollView.height
                        }
                    }
                }
            }
        }

    }
    function setText(message){
        console.log(message)
        information.append(message)
    }
}