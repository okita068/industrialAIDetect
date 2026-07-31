import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
Item {
    id:root
    signal switchToLogin()
    signal registerSuccess()
    Rectangle{
        anchors.fill: parent
        gradient: Gradient {
            GradientStop {
                position: 0
                color: "#0f2027"
            }
            GradientStop {
                position: 0.5
                color: "#203a43"
            }
            GradientStop {
                position: 1
                color: "#2c5364"
            }
            orientation: Gradient.Vertical
        }

        // 居中卡片
        Rectangle {
            width: 400
            height: 440
            anchors.centerIn: parent
            radius: 16
            color: "#1a1a2e"
            border.color: "#3a86ff"
            border.width: 1.5
            opacity: 0.95

            ColumnLayout{
                anchors.fill: parent
                anchors.margins: 36
                spacing: 16

                // 标题
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: "用户注册"
                    color: "#ffffff"
                    font.pixelSize: 24
                    font.bold: true
                    Layout.bottomMargin: 8
                }

                // 用户名
                Text {
                    text: "用户名"
                    color: "#a0c4ff"
                    font.pixelSize: 14
                }
                Rectangle {
                    Layout.fillWidth: true
                    height: 40
                    radius: 8
                    color: "#16213e"
                    border.color: username.focus ? "#3a86ff" : "#334155"
                    border.width: 1.5
                    TextField{
                        id:username
                        anchors.fill: parent
                        anchors.margins: 2
                        color: "#e0e0e0"
                        font.pixelSize: 14
                        background: Rectangle { color: "transparent" }
                    }
                }

                // 密码
                Text {
                    text: "密码"
                    color: "#a0c4ff"
                    font.pixelSize: 14
                }
                Rectangle {
                    Layout.fillWidth: true
                    height: 40
                    radius: 8
                    color: "#16213e"
                    border.color: password.focus ? "#3a86ff" : "#334155"
                    border.width: 1.5
                    TextField{
                        id:password
                        anchors.fill: parent
                        anchors.margins: 2
                        echoMode: TextInput.Password
                        color: "#e0e0e0"
                        font.pixelSize: 14
                        background: Rectangle { color: "transparent" }
                    }
                }

                // 确认密码
                Text {
                    text: "确认密码"
                    color: "#a0c4ff"
                    font.pixelSize: 14
                }
                Rectangle {
                    Layout.fillWidth: true
                    height: 40
                    radius: 8
                    color: "#16213e"
                    border.color: confirmPassword.focus ? "#3a86ff" : "#334155"
                    border.width: 1.5
                    TextField{
                        id:confirmPassword
                        anchors.fill: parent
                        anchors.margins: 2
                        echoMode: TextInput.Password
                        color: "#e0e0e0"
                        font.pixelSize: 14
                        background: Rectangle { color: "transparent" }
                    }
                }

                Item { Layout.fillHeight: true }

                // 按钮行
                RowLayout{
                    Layout.fillWidth: true
                    spacing: 16
                    Button{
                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        text: "注册"
                        font.pixelSize: 15
                        font.bold: true
                        background: Rectangle {
                            radius: 8
                            color: parent.pressed ? "#2563eb" : "#3a86ff"
                        }
                        contentItem: Text {
                            text: parent.text
                            font: parent.font
                            color: "#ffffff"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if(username,text=="" ||  password.text ==""|| confirmPassword.text=="")
                            {
                                messagebox.open("警告","有项目为空");
                            }
                            else if(password.text != confirmPassword.text)
                            {
                                messagebox.open("警告","两次密码不一样");
                            }else{
                                var result = dataSql.myRegister(username.text,password.text);
                                if(result){
                                    switchToLogin()
                                }else{
                                    messagebox.open("警告","用户名已存在");
                                }
                            }
                        }
                    }
                    Button{
                        Layout.fillWidth: true
                        Layout.preferredHeight: 42
                        text: "已有账号，去登录"
                        font.pixelSize: 15
                        font.bold: true
                        background: Rectangle {
                            radius: 8
                            color: parent.pressed ? "#1e3a5f" : "#1e4976"
                            border.color: "#3a86ff"
                            border.width: 1
                        }
                        contentItem: Text {
                            text: parent.text
                            font: parent.font
                            color: "#a0c4ff"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            switchToLogin()
                        }
                    }
                }
            }
        }
    }

    MessageBox{
        id:messagebox
        anchors.centerIn: parent
    }
}
