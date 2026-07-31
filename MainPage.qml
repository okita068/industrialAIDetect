
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
Item {
  id:root
  visible: true
  property alias item1: item1
  property var currentFiles:[]
  property bool isSave
  property int resultType:0    //0默认无结果，1表示图片结果，2表示视频结果
  property string currentMode:"image"
  property string currentOutputPath:""
  property string currentModePath:""
  property var modelPath
  property int size :0
  property real confidence:0
  property real iou: 0
  property string monitorUrl
  property string monitorMode
  property int localMonitorIndex
  property var result
  //图片显示需要的
  property int currentIndex
  property var imageSource

  //结果视频路径
  property var videoSource


  height: 1000
  width: 1400

  Component.onCompleted: {
    // 连接信号
    backend.DetectionFinished.connect(function(results,mode) {
      //根据型号传过来的mode判断ui更新逻辑
      progress.setText("任务完成")
      if(mode ==="image"||mode ==="directory"){
        root.result = results
        root.resultType=1
        currentIndex=1
        root.imageSource=Qt.binding(function(){
          return result[currentIndex-1]["outputPath"]
        })
        view.setPage(currentIndex,result.length)
        view.showImage(imageSource)
        console.log("收到异步结果，数量:", results.length)
      }else if(mode==="video"){
        root.result=results
        root.resultType=2
        root.videoSource=result[0]["outputPath"]
        view.setVideo(root.videoSource)
        view.showVideo()
      }
    })

    backend.frameUpdated.connect(function(){
      view.showMonitorImage()
    })

    backend.Message.connect(function(msg) {
      information.setText(msg)
    })


    backend.taskStart.connect(function(total){
      progress.setText("任务执行中")
    })

    backend.updateProgress.connect(function(current,total){
      progress.setValue(current*1.0/total)
    })

    backend.MonitorQuit.connect(function(){
      backend.stopMonitorDetection()
      detectModule.monitorButtonText="打开摄像头"
    })

  }

  Rectangle{
    id:rec
    width: parent.width/2
    height: parent.height
    anchors.left: parent.left
    anchors.top:parent.top
    color: "#0f172a"
    ColumnLayout{
      anchors.fill: parent
      spacing: 20
      anchors.leftMargin: 90
      anchors.topMargin: 40
      ModelSetting{
        id:model
        onModelPathChange: {
          root.modelPath=modelPath
        }
        onModelChange: {
          root.confidence=confidence
          root.iou=iou
          root.size=imageSize
        }
      }
      DetectSetting{
        id:detectModule
        onInputChange:{
          root.currentFiles=files

        }
        onIsSaveChange: {
          root.isSave=save
        }
        onModeChange: {
          root.currentMode=mode
        }
        onOutputChange: {
          root.currentOutputPath=outputPath
        }
        onStartDetect: {
          clearResult()
          view.clear()
          if(root.modelPath=="" || root.confidence==""|| root.iou==""||root.size=="" || root.currentFiles==[]){
            messagebox.open("警告","关键信息不能为空");
          }else{
            if(root.isSave=="true" && root.currentOutputPath==""){
              messagebox.open("警告","保存路径为空");
            }else{
              backend.startDetectBatch(root.currentFiles,root.currentOutputPath,root.modelPath,root.confidence,root.iou,root.size,root.currentMode,root.isSave)
            }
          }
        }
        onOpenMonitor: {
          if(root.modelPath=="" || root.confidence==""|| root.iou==""||root.size=="")
          {
            messagebox.open("警告","模型设置信息不能为空");
          }else{
            if(root.isSave=="true" && root.currentOutputPath==""){
              messagebox.open("警告","保存路径为空");
            }else{
              if(root.monitorMode=="remote" && root.monitorUrl=="")
              {
                messagebox.open("警告","摄像头地址不能为空");
              }
              else{
                console.log(root.monitorUrl)
                backend.startMonitorDetection(root.modelPath,root.confidence,root.iou,root.size,root.isSave,root.currentOutputPath,root.monitorMode,root.localMonitorIndex,root.monitorUrl)
                detectModule.monitorButtonText="停止"

              }
            }
          }
        }
        onStopMonitor: {
          backend.stopMonitorDetection()
          detectModule.monitorButtonText="打开摄像头"
          view.clear()
        }
        onMonitorIndexChange: {root.localMonitorIndex=index}
        onMonitorModeChange: { root.monitorMode=monitorMode}
        onMonitorUrlChange:function(url) {root.monitorUrl=url}
      }
      Progress{
        width:model.width
        id:progress
      }
      Item{
        id: item1
        Layout.fillHeight: true
      }
    }
  }

  Rectangle{
    width: parent.width/2
    height: parent.height
    anchors.left:rec.right
    anchors.top: parent.top
    color: "#111827"
    ColumnLayout{
      anchors.fill: parent
      anchors.margins: 20
      spacing: 20
      ResultPreview{
        id:view
        Layout.fillWidth: true
        Layout.preferredHeight: root.height*0.7
        //上一页逻辑
        onPrev: {
          if(root.resultType==1&&root.currentIndex>1){
            root.currentIndex--;
            view.setPage(currentIndex,result.length)
            view.showImage(root.imageSource)
          }
        }
        //下一页逻辑
        onNext: {
          if(root.resultType==1&&root.currentIndex<root.result.length){
            root.currentIndex++;
            view.setPage(currentIndex,root.result.length)
            view.showImage(root.imageSource)
          }
        }
        onClearView: {
          clearResult()
        }
      }
      CMDOutPut{
        id:information
        Layout.fillWidth: true
        Layout.fillHeight: true
      }
    }
  }
  MessageBox{
    id:messagebox
    anchors.centerIn: parent
  }

  function clearResult(){
    root.resultType=0
    root.result=[]
    root.imageSource=""
    root.currentIndex=0
    root.videoSource=""
  }
}
