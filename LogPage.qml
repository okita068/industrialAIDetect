import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    width: 1400
    height: 1000

    property var logList: []

    Component.onCompleted: {
        refreshLogs()
    }

    function refreshLogs() {
        logList = dataSql.getAllLogs()
    }

    Rectangle {
        anchors.fill: parent
        color: "#0f172a"

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 30
            spacing: 20

            // 标题栏
            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: 50

                Text {
                    text: "检测日志"
                    font.bold: true
                    font.pointSize: 22
                    color: "#e2e8f0"
                }
                Item { Layout.fillWidth: true }
                Button {
                    text: "刷新"
                    font.bold: true
                    font.pointSize: 12
                    Layout.preferredWidth: 80
                    Layout.preferredHeight: 36
                    background: Rectangle {
                        radius: 6
                        color: parent.pressed ? "#1e40af" : "#2563eb"
                    }
                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: "#ffffff"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        refreshLogs()
                    }
                }
            }

            // 表头
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                color: "#1e293b"
                radius: 6

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16
                    anchors.rightMargin: 16

                    Text { text: "时间"; font.bold: true; font.pointSize: 11; color: "#94a3b8"; Layout.preferredWidth: 160 }
                    Text { text: "检测总数"; font.bold: true; font.pointSize: 11; color: "#94a3b8"; Layout.preferredWidth: 80; horizontalAlignment: Text.AlignHCenter }
                    Text { text: "良品率"; font.bold: true; font.pointSize: 11; color: "#94a3b8"; Layout.preferredWidth: 80; horizontalAlignment: Text.AlignHCenter }
                    Text { text: "次品率"; font.bold: true; font.pointSize: 11; color: "#94a3b8"; Layout.preferredWidth: 80; horizontalAlignment: Text.AlignHCenter }
                    Text { text: "缺陷详情"; font.bold: true; font.pointSize: 11; color: "#94a3b8"; Layout.fillWidth: true }
                }
            }

            // 日志列表
            ListView {
                id: logListView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: 8
                model: logList

                delegate: Rectangle {
                    width: logListView.width
                    height: 60
                    radius: 8
                    color: "#1e293b"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 16
                        anchors.rightMargin: 16

                        Text {
                            text: modelData["timestamp"]
                            font.pointSize: 11
                            color: "#e2e8f0"
                            Layout.preferredWidth: 160
                        }
                        Text {
                            text: modelData["totalCount"]
                            font.pointSize: 11
                            color: "#e2e8f0"
                            Layout.preferredWidth: 80
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Text {
                            text: modelData["goodRate"].toFixed(1) + "%"
                            font.pointSize: 11
                            color: "#2ecc71"
                            Layout.preferredWidth: 80
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Text {
                            text: modelData["defectRate"].toFixed(1) + "%"
                            font.pointSize: 11
                            color: "#e74c3c"
                            Layout.preferredWidth: 80
                            horizontalAlignment: Text.AlignHCenter
                        }
                        Text {
                            text: modelData["defectDetail"]
                            font.pointSize: 10
                            color: "#94a3b8"
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            maximumLineCount: 2
                        }
                    }
                }

                // 空状态提示
                Text {
                    anchors.centerIn: parent
                    visible: logList.length === 0
                    text: "暂无日志记录"
                    font.pointSize: 16
                    color: "#475569"
                }
            }
        }
    }
}
