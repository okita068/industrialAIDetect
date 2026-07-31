import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtCharts
Item {
    id:root
    width: 1400
    height: 1000
    property bool havePhoto:false
    property var result
    property int currentIndex:0
    property string ip
    property int port:-1
    property int serverID:-1
    Component.onCompleted: {
        backend.setPieSeries(productRate,defectRate)
        backend.information.connect(function(msg) {
            information.setText(msg)
        })

        backend.updateResult.connect(function(results) {
            root.result=results
            if(root.havePhoto==false){
                currentIndex=1
                view.showImage(result[currentIndex-1]["outputPath"])
                root.havePhoto=true
            }
            view.setPage(currentIndex,result.length)

        })

        backend.pclConnected.connect(function(){
            pclState.text="下位机状态：已连接"
        })

        backend.pclDisconnect.connect(function(){
            pclState.text="下位机状态：未连接"
        })

        backend.modbusSlaveDisconnect.connect(function(){
            console.log("收到断开连接")
            modbusControl.text="连接"
        })
        backend.modbusConnected.connect(function(){
            console.log("receive")
            modbusControl.text="断开"
        })
        backend.modbusConnecting.connect(function(){
            modbusControl.text="连接中"
        })
        backend.stopSimulate.connect(function(){
            simulate.text="开始模拟"
            simulate.enabled=true
        })
    }
    Rectangle{
        id:rec
        width:root.width/2
        height: parent.height
        anchors.left: parent.left
        anchors.top: parent.top
        color: "#0f172a"
        ColumnLayout{
            anchors.fill: parent
            spacing: 20
            anchors.leftMargin: 100
            anchors.topMargin: 40
            anchors.rightMargin: 100
            ColumnLayout{
                Button{
                    Layout.fillWidth: true
                    text: "监听"
                    font.bold: true
                    font.pointSize: 14
                    Layout.preferredHeight: 40
                    background: Rectangle {
                        radius: 8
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
                        if(text=="监听"){
                            backend.startListen();
                            text="停止"
                        }else if(text=="停止"){
                            backend.stopListen();
                            text="监听"
                        }
                    }
                }
                Text {
                    id:pclState
                    font.styleName: "Bold"
                    font.pointSize: 14
                    color: "#94a3b8"
                    text:"下位机状态：未连接"
                }
                RowLayout{
                    Layout.fillWidth: true
                    Label{
                        color: "#94a3b8"
                        text: "ip地址"
                        font.styleName: "Bold"
                        font.pointSize: 14
                    }
                    TextField{
                        Layout.fillWidth: true
                        id:ip
                        opacity: 1
                        color: "#e0e0e0"
                        background: Rectangle {
                            radius: 6
                            color: "#1e293b"
                            border.color: ip.focus ? "#3b82f6" : "#334155"
                            border.width: 1
                        }
                        onTextChanged: {
                            root.ip=text;
                        }
                    }
                }
                RowLayout{
                    Layout.fillWidth: true
                    Label{
                        text: "端口"
                        font.styleName: "Bold"
                        font.bold: true
                        font.pointSize: 14
                        color: "#94a3b8"
                    }
                    TextField{
                        Layout.fillWidth: true
                        id:port
                        color: "#e0e0e0"
                        background: Rectangle {
                            radius: 6
                            color: "#1e293b"
                            border.color: port.focus ? "#3b82f6" : "#334155"
                            border.width: 1
                        }
                        onTextChanged: {
                            root.port=text
                        }
                    }
                }
                RowLayout{
                    Layout.fillWidth: true
                    Label{
                        text: "从站 ID"
                        font.pointSize: 14
                        font.styleName: "Bold"
                        color: "#94a3b8"
                    }
                    TextField{
                        Layout.fillWidth: true
                        id:serverID
                        color: "#e0e0e0"
                        background: Rectangle {
                            radius: 6
                            color: "#1e293b"
                            border.color: serverID.focus ? "#3b82f6" : "#334155"
                            border.width: 1
                        }
                        onTextChanged: {
                            root.serverID=text
                        }
                    }
                }
                Button{
                    Layout.fillWidth: true
                    text: "连接"
                    id:modbusControl
                    font.bold: true
                    font.pointSize: 14
                    Layout.preferredHeight: 40
                    background: Rectangle {
                        radius: 8
                        color: parent.pressed ? "#065f46" : "#059669"
                    }
                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: "#ffffff"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        if(text=="连接"){
                            if(root.ip=="" || root.port==-1 || root.serverID==-1){
                                messagebox.open("警告","关键信息不能为空");
                            }else{
                                backend.modbusConnect(root.ip,root.port,root.serverID)
                            }
                        }else if(text=="断开"){
                            backend.modbusDisconnect()
                        }
                    }
                }
                Button{
                    id:simulate
                    Layout.fillWidth: true
                    text: "开始模拟"
                    font.bold: true
                    font.pointSize: 14
                    Layout.preferredHeight: 40
                    background: Rectangle {
                        radius: 8
                        color: parent.pressed ? "#7c3aed" : "#8b5cf6"
                    }
                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: "#ffffff"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    onClicked: {
                        root.result=[]
                        root.havePhoto=false
                        root.currentIndex=0
                        backend.startSimulate()
                        enabled=false
                        text="进行中"
                    }
                }

                ChartView{
                    id:piechart
                    titleColor: "#94a3b8"
                    backgroundColor: "#1e293b"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "良品残次品比例"
                    legend.alignment: Qt.AlignBottom
                    legend.labelColor: "#94a3b8"
                    animationOptions: ChartView.SeriesAnimations
                    PieSeries{
                        id:productRate
                        objectName: "productRate"
                        size:0.8
                        onHovered: (slice, state) => {
                                   if (state) {
                                       slice.exploded = true   // 鼠标悬停时扇区弹出
                                       slice.labelVisible = true
                                   } else {
                                       slice.exploded = false
                                       slice.labelVisible = false
                                   }
                               }
                    }
                }
                ChartView{
                    backgroundColor: "#1e293b"
                    titleColor: "#94a3b8"
                    plotAreaColor: "transparent"

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "缺陷分布"
                    legend.alignment: Qt.AlignBottom
                    legend.labelColor: "#94a3b8"
                    animationOptions: ChartView.SeriesAnimations
                    PieSeries{
                        id:defectRate
                        objectName: "defectRate"
                        size:0.8
                        onHovered: (slice, state) => {
                                   if (state) {
                                       slice.exploded = true   // 鼠标悬停时扇区弹出
                                       slice.labelVisible = true
                                   } else {
                                       slice.exploded = false
                                       slice.labelVisible = false
                                   }
                               }
                    }
                }


            }

            Item{
                Layout.fillHeight: true
            }
        }
    }
    Rectangle{
        anchors.left: rec.right
        width: parent.width/2
        height: parent.height
        anchors.top: parent.top
        color: "#111827"
        ColumnLayout{
            anchors.fill: parent
            anchors.margins: 20
            spacing: 20
            ResultPreview{
                Layout.fillWidth: true
                Layout.preferredHeight: root.height*0.7
                width:root.width/2
                id:view
                onPrev: {
                    if(currentIndex>1){
                        currentIndex--;
                        showImage(result[currentIndex-1]["outputPath"])
                        setPage(currentIndex,result.length)
                    }
                }
                onNext: {
                    if(currentIndex<result.length){
                        currentIndex++
                        showImage(result[currentIndex-1]["outputPath"])
                        setPage(currentIndex,result.length)
                    }
                }
            }
            CMDOutPut{
                id:information
                Layout.fillHeight: true
                Layout.fillWidth: true
            }
        }
    }
    MessageBox{
        id:messagebox
        anchors.centerIn: parent
    }
}
