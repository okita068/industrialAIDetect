import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Dialogs

Item {
    id: root
    width: 500 // 建议给 Item 一个默认宽度，否则在某些容器中可能宽度为0
    height: 400
    anchors.margins: 0
    //自定义属性
    property bool issave:isSave.checked
    property url inputPath :""
    property url outputPath :""
    property string mode:"image"
    property var files:[]
    property bool save:isSave.checked
    property string monitorButtonText :"打开摄像头"
    property string monitorUrl
    property var cameraData:[]
    property string monitorMode:"local"

    //信号
    signal inputChange(url inputPath,var files)
    signal outputChange(url outputPath)
    signal modeChange(string mode)
    signal startDetect()
    signal openMonitor()
    signal stopMonitor()
    signal isSaveChange(bool save)
    signal monitorModeChange(string monitorMode)
    signal monitorUrlChange(string url)
    signal monitorIndexChange(int index)
    ButtonGroup{
        id:detectMode
        onCheckedButtonChanged: {
            if(checkedButton.mode=="monitor"){
                loadCameraData()
            }else{
                root.cameraData=[]
            }
            root.inputPath=""
            mode=checkedButton.mode
            root.modeChange(root.mode)
        }
    }
    ButtonGroup{
        id:monitorMode
        onCheckedButtonChanged: {
            root.monitorMode=monitorMode.checkedButton.mode
            root.monitorUrl=""
            monitorAddress.text=""
            root.monitorModeChange(root.monitorMode)
        }
    }
    Rectangle{
        color: "#1e293b"
        anchors.fill: parent
        anchors.margins: 0
        border.color: "#334155"
        border.width: 1
        radius: 8
        ColumnLayout{
            anchors.fill: parent
            anchors.margins: 0
            spacing: 0
            Rectangle{
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                color: "#0f172a"
                radius: 8
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 8
                    color: parent.color
                }
                Text{
                    text:"推理模式"
                    anchors.centerIn:parent
                    font.bold: true
                    font.pixelSize: 15
                    color: "#60a5fa"
                }
            }
            Item {
                id: name
                Layout.fillHeight: true
                Layout.fillWidth: true
                ColumnLayout{
                    anchors.fill: parent
                    spacing: 10
                    anchors.margins: 15

                    RowLayout{
                        Text {
                            text:"推理模式"
                            color: "#94a3b8"
                            font.pixelSize: 13
                        }
                        RadioButton{
                            text: "图片模式"
                            property string mode:"image"
                            checked: true
                            ButtonGroup.group: detectMode
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        RadioButton{
                            text: "文件夹模式"
                            property string mode:"directory"
                            ButtonGroup.group: detectMode
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        RadioButton{
                            text: "视频模式"
                            property string mode:"video"
                            ButtonGroup.group: detectMode
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        RadioButton{
                            text: "摄像头模式"
                            property string mode:"monitor"
                            ButtonGroup.group: detectMode
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }


                    RowLayout{
                        Layout.margins: 10
                        visible: detectMode.checkedButton.mode!=="monitor"
                        Text {
                            text: "输入路径"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 60
                        }
                        TextField{
                            id:inputFilePath
                            text: root.inputPath
                            Layout.fillWidth: true
                            color: "#e0e0e0"
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: inputFilePath.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                        }
                        Button{

                            text: "选择文件"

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
                                //根据选择模式配置fileDialog的过滤器
                                if(detectMode.checkedButton.mode==="image")
                                {
                                    fileInput.currentFiter=["Image Files (*.jpg *.png *.bmp)", "All Files (*)"]
                                    fileInput.open()
                                }else if(detectMode.checkedButton.mode==="video")
                                {
                                    fileInput.currentFiter=["Video Files (*.mp4 *.avi *.mkv *.mov)", "All Files (*)"]
                                    fileInput.open()
                                }
                                else{
                                    directoryInput.open()
                                }
                            }
                        }
                    }

                    RowLayout{
                        Layout.margins: 10
                        Text {
                            text: "输出路径"
                            color: "#94a3b8"
                            font.pixelSize: 13
                            Layout.preferredWidth: 60
                        }
                        TextField{
                            id:saveFilePath
                            Layout.fillWidth: true
                            text: root.outputPath
                            color: "#e0e0e0"
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: saveFilePath.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                        }
                        Button{
                            text: "选择输出目录"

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
                                directoryOutPut.open()
                            }
                        }
                    }
                    RowLayout{

                        CheckBox{
                            id:isSave
                            text: "保存检测结果"
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                root.isSaveChange(root.issave)
                            }
                        }
                    }

                    RowLayout{
                        Layout.rightMargin:10
                        visible: detectMode.checkedButton.mode !=="monitor"
                        Button{
                            text: "开始推理"
                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
                            font.bold: true
                            background: Rectangle {
                                radius: 8
                                color: parent.pressed ? "#065f46" : "#059669"
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "#ffffff"
                                font.pixelSize: 14
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                root.startDetect()
                            }
                        }
                    }

                    RowLayout{
                        visible: detectMode.checkedButton.mode=="monitor"
                        RadioButton{
                            text: "本地摄像头"
                            property string mode:"local"
                            ButtonGroup.group: monitorMode
                            checked: true
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                        RadioButton{
                            text: "远程摄像头"
                            property string mode:"remote"
                            ButtonGroup.group: monitorMode
                            contentItem: Text {
                                text: parent.text
                                color: "#e0e0e0"
                                font.pixelSize: 13
                                leftPadding: parent.indicator.width + parent.spacing
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                    RowLayout{
                        visible:detectMode.checkedButton.mode=="monitor" && monitorMode.checkedButton.mode=="local"
                        Text {
                            text:"摄像头列表"
                            color: "#94a3b8"
                            font.pixelSize: 13
                        }
                        ComboBox{
                            id:cameraList
                            model: root.cameraData
                            onCurrentTextChanged:(text)=>{
                               // trans(text)
                                root.monitorIndexChange(cameraHelper.getOpencvID(text))
                            }
                        }
                    }
                    RowLayout{
                        visible:detectMode.checkedButton.mode=="monitor" && monitorMode.checkedButton.mode=="remote"
                        Text {
                            text:"摄像头地址"
                            color: "#94a3b8"
                            font.pixelSize: 13
                        }
                        TextField{
                            id:monitorAddress
                            color: "#e0e0e0"
                            background: Rectangle {
                                radius: 6
                                color: "#0f172a"
                                border.color: monitorAddress.focus ? "#3b82f6" : "#334155"
                                border.width: 1
                            }
                            onTextChanged: {
                                root.monitorUrl=text
                                updateTimer.restart()
                            }
                        }
                    }

                    RowLayout{
                        visible: detectMode.checkedButton.mode==="monitor"
                        Button{
                            id:monitor
                            text: root.monitorButtonText
                            Layout.fillWidth: true
                            Layout.preferredHeight: 38
                            font.bold: true
                            background: Rectangle {
                                radius: 8
                                color: parent.pressed ? "#1e40af" : "#2563eb"
                            }
                            contentItem: Text {
                                text: parent.text
                                color: "#ffffff"
                                font.pixelSize: 14
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if(text=="打开摄像头"){
                                    root.openMonitor()
                                }else if(text=="停止"){
                                    root.stopMonitor()
                                }
                            }
                        }
                    }



                }
            }


        }

    }
    FileDialog{
        id:fileInput
        title: "选择输入路径"
        property  var currentFiter:["Image Files (*.jpg *.png *.bmp)"]
        nameFilters: currentFiter
        fileMode: FileDialog.OpenFile
        onAccepted: {
            var path=imageHelper.transfromImagePath(fileInput.selectedFile)
            root.inputPath=path
            files=[]
            files.push(path)
            root.inputChange(root.inputPath,files)
        }
        onRejected: {
            console.log("未选择文件");
        }
    }
    FolderDialog{
        id:directoryInput
        title: "请选择文件夹"
        onAccepted: {
            var path=directoryInput.currentFolder
            root.inputPath=path
            files=[]
            files=imageHelper.getImagesFromFolder(path)
            console.log(files)
            root.inputChange(root.inputPath,files)
        }
        onRejected: {
            console.log("未选择文件夹");
        }
    }

    FolderDialog{
        id:directoryOutPut
        title: "请选择文件夹"
        onAccepted: {
            var path=directoryOutPut.currentFolder
            console.log(path)
            root.outputPath=path
            root.outputChange(root.outputPath)
        }
        onRejected: {
            console.log("未选择文件夹");
        }
    }
    Timer{
        id:updateTimer
        interval: 500
        onTriggered: {
            root.monitorUrlChange(root.monitorUrl)
        }
    }
    function loadCameraData(){
        //root.cameraData=cameraHelper.getOpencvCameras()
        //root.monitorIndexChange(root.cameraData[0])
        root.cameraData = cameraHelper.getAvailableCameras()
        root.monitorIndexChange(cameraHelper.getOpencvID(root.cameraData[0]))
        console.log("cameraData:",cameraData)
    }

    function trans(string){
        root.monitorIndexChange(number(cameraList.currentText))
    }
}
