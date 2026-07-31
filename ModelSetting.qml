import QtQuick
import QtQuick.Layouts
import QtQuick.Controls 2.15
import QtQuick.Dialogs
Item {
    id: root
    width: 500 // 建议给 Item 一个默认宽度，否则在某些容器中可能宽度为0
    height: 400
    anchors.margins: 0
    property url modelPath:""
    property real confidence:0
    property real iou:0
    property int imageSize:0
    signal modelChange(real confidence,real iou,real imageSize)
    signal modelPathChange(url modelPath)
    // 1. 主容器：带背景和边框的矩形
    Rectangle {
        id: rec
        anchors.fill: parent
        anchors.margins: 0
        color: "#1e293b"
        border.color: "#334155"
        border.width: 1
        radius: 8

        // 2. 垂直布局管理器：管理标题和内容
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 0
            spacing: 0

            // --- 标题栏 ---
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                color: "#0f172a"
                radius: 8
                // 底部遮罩让只有顶部圆角
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 8
                    color: parent.color
                }
                Text {
                    text: "模型设置"
                    font.bold: true
                    font.pixelSize: 15
                    color: "#60a5fa"
                    anchors.centerIn: parent
                }
            }

            // --- 内容区域 ---
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 15
                    spacing: 12

                    // --- 模型路径 ---
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "模型路径:"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 80
                        }
                        TextField {
                            id: modelpath
                            color: "#e0e0e0"
                            Layout.fillWidth: true
                            text: root.modelPath
                            placeholderText: "选择文件..."
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: modelpath.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                        }
                        Button {
                            id: selectModelPath
                            text: "浏览"
                            background: Rectangle {
                                radius: 6
                                color: parent.pressed ? "#1e40af" : "#2563eb"
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "#ffffff"
                                font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                fileDialog.open()
                            }
                        }
                    }

                    // --- 置信度阈值 ---
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "置信度阈值:"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 80
                        }
                        TextField {
                            id: confidenceValue
                            text: root.confidence
                            color: "#e0e0e0"
                            font.weight: Font.Normal
                            transformOrigin: Item.Center
                            Layout.fillWidth: true
                            validator: DoubleValidator { bottom: 0.0; top: 1.0 }
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: confidenceValue.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                            onTextChanged: {
                                root.confidence=text
                                updateTimer.restart()
                            }
                        }
                    }

                    // --- IOU 阈值 ---
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "IOU 阈值:"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 80
                        }
                        TextField {
                            id: iouValue
                            text: root.iou
                            color: "#e0e0e0"
                            Layout.fillWidth: true
                            validator: DoubleValidator { bottom: 0.0; top: 1.0 }
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: iouValue.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                            onTextChanged: {
                                root.iou=text
                                updateTimer.restart()
                            }
                        }
                    }

                    // --- 图像尺寸 ---
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "图像尺寸:"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 80
                        }
                        TextField {
                            id: imageSize
                            Layout.fillWidth: true
                            text: root.imageSize
                            color: "#e0e0e0"
                            validator: IntValidator { bottom: 32; top: 4096 }
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: imageSize.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                            onTextChanged: {
                                root.imageSize=text
                                updateTimer.restart()
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }
            }
        }
    }
    //定时器
    Timer{
        id:updateTimer
        interval: 500
        onTriggered: {
            root.modelChange(root.confidence,root.iou,root.imageSize)
            backend.setModelParameter(root.confidence,root.iou,root.imageSize)
        }
    }

    FileDialog{
        id:fileDialog
        title: "请选择模型"
        nameFilters: ["Model Files (*.onnx *.pt *.engine)", "All Files (*)"]
        fileMode: FileDialog.OpenFile
        onAccepted: {
            var path=fileDialog.selectedFile
            root.modelPath=path
            root.modelPathChange(root.modelPath)
            backend.setModelPath(root.modelPath)
        }
        onRejected: {
            console.log("未选择模型");
        }
    }


}