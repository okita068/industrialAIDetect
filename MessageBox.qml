import QtQuick
import QtQuick.Controls
Item {
    id:root
    property string title
    property string text
    Dialog{
        id:messagebox
        title:root.title
        standardButtons: Dialog.Ok || Dialog.Cancel
        width: 200
        Label{
            text: root.text
            wrapMode: Text.WordWrap
        }
    }
//打开函数
    function open(title,text){

        root.title=title
        root.text=text
        messagebox.open()
    }
}
