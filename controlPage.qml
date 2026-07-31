import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
Item {
    SwipeView {
        id: swipeView
        anchors.fill: parent

        MainPage{}
        Simulate{}
    }

    // 配合指示器使用
    PageIndicator {
        count: swipeView.count
        currentIndex: swipeView.currentIndex
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
    }
}
