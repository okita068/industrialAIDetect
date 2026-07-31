import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    SwipeView {
        id: swipeView
        anchors.fill: parent

        MainPage{}
        Simulate{}
        LogPage{}
    }

    // 配合指示器使用
    PageIndicator {
        count: swipeView.count
        currentIndex: swipeView.currentIndex
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        interactive: true

        delegate: Rectangle {
            width: index === swipeView.currentIndex ? 24 : 8
            height: 8
            radius: 4
            color: index === swipeView.currentIndex ? "#3b82f6" : "#475569"
            Behavior on width { NumberAnimation { duration: 200 } }
            Behavior on color { ColorAnimation { duration: 200 } }
        }
    }
}
