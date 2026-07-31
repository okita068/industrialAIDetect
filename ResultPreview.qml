import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtMultimedia
Item {
    id:root
    anchors.margins: 0
    property string pageText:"无"
    signal next()
    signal prev()
    signal clearView()
    ColumnLayout{
        anchors.fill: parent
        spacing: 0
        anchors.margins: 0
        Rectangle{
            color: "black"
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            ColumnLayout{
                anchors.fill: parent
                Rectangle{
                    color: "#0f172a"
                    Layout.fillWidth: true
                    Layout.preferredHeight: 40
                    radius: 8
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: 8
                        color: parent.color
                    }
                    Text {
                        color: "#60a5fa"
                        text: "检测结果预览"
                        anchors.centerIn:parent
                        font.bold: true
                        font.pixelSize: 15
                    }
                }
                StackLayout{
                    id:preview
                    currentIndex: 0
                    clip: true
                    //height: 360
                    //width:1920
                    Flickable {
                            id: flickable
                            anchors.fill: parent
                            boundsBehavior: Flickable.StopAtBounds

                            // ⭐ 内容尺寸必须基于 Image 的原始尺寸(未缩放前) × scale
                            contentWidth: imageView.implicitWidth * imageView.scale
                            contentHeight: imageView.implicitHeight * imageView.scale

                            Image {
                                id: imageView
                                // ❌ 删除 width: root.width 和 height: 500
                                // ✅ 让 Image 保持原始分辨率，由 Flickable 控制显示范围
                                sourceSize.width: 800  // 根据实际图片调整
                                sourceSize.height: 600

                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                                smooth: true
                                transformOrigin: Item.TopLeft // ⭐ Pinch/WheelHandler 必须配合 TopLeft

                                // ⭐ 居中显示：当图片缩放到比 Flickable 小时，自动居中
                                x: Math.max(0, (flickable.width - implicitWidth * scale) / 2)
                                y: Math.max(0, (flickable.height - implicitHeight * scale) / 2)

                                source: "" // C++ 端赋值
                            }

                            WheelHandler {
                                id: wheelHandler
                                target: flickable
                                rotationScale: 0 // 禁用默认行为

                                onWheel: (wheel) => {
                                    var delta = wheel.angleDelta.y > 0 ? 1.1 : 0.9
                                    var newScale = Math.max(0.5, Math.min(5.0, imageView.scale * delta))

                                    if (Math.abs(newScale - imageView.scale) < 0.001) return

                                    // ⭐ 修正：使用 implicitWidth/Height 作为计算基准
                                    var baseW = imageView.implicitWidth
                                    var baseH = imageView.implicitHeight

                                    // 鼠标在内容区的绝对坐标
                                    var mouseContentX = wheel.x + flickable.contentX
                                    var mouseContentY = wheel.y + flickable.contentY

                                    // 相对于当前缩放后图片的位置比例
                                    var relX = mouseContentX / (baseW * imageView.scale)
                                    var relY = mouseContentY / (baseH * imageView.scale)

                                    // 应用新缩放
                                    imageView.scale = newScale

                                    // 重新计算 contentX/Y 保持鼠标指向点不动
                                    flickable.contentX = relX * (baseW * newScale) - wheel.x
                                    flickable.contentY = relY * (baseH * newScale) - wheel.y

                                    // 延迟一帧再回弹，避免与本次赋值冲突
                                    Qt.callLater(function() { flickable.returnToBounds() })
                                }
                            }
                        }

                    Item {
                        width: root.width
                        height: 500
                        MediaPlayer {
                            id: mediaPlayer
                            autoPlay: false
                            videoOutput: videoOutPut
                            onDurationChanged: {
                                totalTime.text=formatTime(duration)
                                timeLine.from=0
                                timeLine.to=duration
                                currentTime.text=Qt.binding(function(){
                                    return formatTime(position)
                                })
                                timeLine.value=Qt.binding(function(){
                                    return position
                                })
                            }
                        }
                        VideoOutput {
                            id:videoOutPut
                            anchors.fill: parent
                            fillMode: VideoOutput.PreserveAspectFit

                            MouseArea{
                                anchors.top: parent.top
                                width: parent.width
                                height: parent.height*0.9
                                onClicked: {
                                    if(mediaPlayer.source!="" && mediaPlayer.playing){
                                        mediaPlayer.pause()
                                    }else if(mediaPlayer.source!="" && (!mediaPlayer.playing) )
                                    {
                                        mediaPlayer.play()
                                    }
                                }
                            }
                            RowLayout{
                                anchors.bottom: parent.bottom
                                width: parent.width
                                height: parent.height*0.1
                                spacing: 0
                                Text{
                                    color:"white"
                                    Layout.fillWidth: true
                                    id:currentTime
                                    text: "0.0"
                                }
                                Slider{
                                    Layout.fillWidth: true
                                    id:timeLine
                                    onMoved: {
                                        mediaPlayer.position=value
                                    }
                                }
                                Text{
                                    color: "white"
                                    Layout.fillWidth: true
                                    id:totalTime
                                    text: "0.0"
                                }
                            }
                        }
                    }
                }
            }
        }
        Item {
            id: item1
            Layout.fillWidth: true
            RowLayout{
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10
                MButton{
                    Layout.fillWidth: true
                    buttonText: "上一张"
                    onClicked: {
                        root.prev()
                    }
                }
                MButton{
                    id:page
                    Layout.fillWidth: true
                    buttonText:root.pageText
                }
                MButton{
                    Layout.fillWidth: true
                    buttonText: "下一张"
                    onClicked: {
                        root.next()
                    }
                }
                MButton{
                    Layout.fillWidth: true
                    buttonText: "关闭浏览器"
                    onClicked: {
                        root.clear()
                        root.clearView()
                    }
                }
            }
        }
    }
    function showImage(src){
        preview.currentIndex=0;
        src = src.replace(/\\/g, "/");
        if (!src.startsWith("file:///")) {
            src = "file:///" + src;
        }
        imageView.source=src;
    }
    function setVideo(src){
        preview.currentIndex=1;
        mediaPlayer.source=src;
    }
    function showVideo(){
        mediaPlayer.play();
        console.log("视频播放")
        console.log(mediaPlayer.source)
    }
    function setPage(currentPage,totalPage){
        var current = Number(currentPage) || 1;
        var total = Number(totalPage) || 0;
        root.pageText=current + "/" + total;
    }

    function clear(){
        imageView.source=""
        mediaPlayer.source=""
        currentTime.text="0"
        totalTime.text="0"
        pageText="无"
    }

    function showMonitorImage(){
        preview.currentIndex=0
        imageView.source="image://live/frame?t=" + Date.now()

    }

    function formatTime(milliseconds) {
        if (milliseconds <= 0 || !isFinite(milliseconds)) {
            return "00:00"
        }

        var totalSeconds = Math.floor(milliseconds / 1000)
        var hours = Math.floor(totalSeconds / 3600)
        var minutes = Math.floor((totalSeconds % 3600) / 60)
        var seconds = totalSeconds % 60

        // 补零格式化
        var hoursStr = hours > 0 ? String(hours).padStart(2, '0') + ":" : ""
        var minutesStr = String(minutes).padStart(2, '0')
        var secondsStr = String(seconds).padStart(2, '0')

        return hoursStr + minutesStr + ":" + secondsStr
    }
}
