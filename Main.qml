import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic


Window {
  id:root
  width:700
  height: 700
  visible: true
  color: "#0f172a"
  StackView{
    anchors.fill: parent
    id:stackView
    initialItem:Login{
      anchors.centerIn: parent
      onSwitchToRegister: {
        stackView.push(registerComponet)
      }
      onLoginSuccess: {
        root.width=1400
        root.height=1000
        stackView.replace(mainPageComponet)
      }
    }

  }
  Component{
    id:registerComponet
    Register{
      anchors.centerIn: parent
      onSwitchToLogin: {
        stackView.pop()
      }
    }
  }
  Component{
    id:mainPageComponet
    MainWindow{
      anchors.fill: parent
    }
  }
}