import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1120
    height: 760
    visible: true
    title: "ЛР-3: Сеть Хопфилда (128 нейронов)"
    color: "#f4f5f7"

    property int selectedClass: 0

    // Возвращает все результаты тестирования или только элементы выбранного класса.
    function filteredResults() {
        if (selectedClass === 0)
            return resultsModel
        var list = []
        for (let i = 0; i < resultsModel.length; ++i) {
            if (resultsModel[i].classId === selectedClass)
                list.push(resultsModel[i])
        }
        return list
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: headerRow.implicitHeight + 20
            radius: 10
            color: "#ffffff"
            border.color: "#dcdde1"

            RowLayout {
                id: headerRow
                anchors.fill: parent
                anchors.margins: 10
                spacing: 16

                ColumnLayout {
                    spacing: 2
                    Text {
                        text: "Восстановление рукописных букв — сеть Хопфилда (128 нейронов)"
                        font.pixelSize: 18
                        font.bold: true
                        color: "#1e272e"
                    }
                    Text {
                        text: "Метод: " + trainRuleText
                              + " | точно восстановлено: " + exactMatches + " / " + totalTests
                              + " (" + accuracyText + ")"
                        font.pixelSize: 14
                        color: exactMatches === totalTests ? "#1e8449" : "#b9770e"
                    }
                }

                Item { Layout.fillWidth: true }

                Row {
                    spacing: 6

                    Button {
                        text: "Все"
                        highlighted: window.selectedClass === 0
                        onClicked: window.selectedClass = 0
                    }

                    Repeater {
                        model: referenceModel
                        Button {
                            required property var modelData
                            text: modelData.classId + " \"" + modelData.label + "\""
                            highlighted: window.selectedClass === modelData.classId
                            onClicked: window.selectedClass = modelData.classId
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: refRow.implicitHeight + 16
            radius: 10
            color: "#ffffff"
            border.color: "#dcdde1"

            RowLayout {
                id: refRow
                anchors.fill: parent
                anchors.margins: 8
                spacing: 18

                Text {
                    text: "Эталоны:"
                    font.pixelSize: 13
                    font.bold: true
                    color: "#2f3640"
                }

                Repeater {
                    model: referenceModel
                    Row {
                        required property var modelData
                        spacing: 6
                        Rectangle {
                            width: 34
                            height: 66
                            color: "#ffffff"
                            border.color: "#bdc3c7"
                            Image {
                                anchors.fill: parent
                                anchors.margins: 1
                                source: modelData.image
                                smooth: false
                                fillMode: Image.PreserveAspectFit
                            }
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.classId + " \"" + modelData.label + "\""
                            font.pixelSize: 13
                            color: "#2f3640"
                        }
                    }
                }

                Item { Layout.fillWidth: true }
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            GridView {
                id: grid
                width: parent.width
                cellWidth: 268
                cellHeight: 215
                model: window.filteredResults()

                delegate: Item {
                    required property var modelData
                    width: grid.cellWidth
                    height: grid.cellHeight

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 6
                        radius: 8
                        color: "#ffffff"
                        border.width: 2
                        border.color: modelData.ok ? "#2ecc71" : "#e74c3c"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: modelData.classId + " \"" + modelData.expectedLabel
                                          + "\" · " + modelData.fileName
                                    font.pixelSize: 12
                                    font.bold: true
                                    color: "#2f3640"
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                                Rectangle {
                                    radius: 4
                                    color: modelData.ok ? "#d4efdf" : "#fadbd8"
                                    implicitWidth: badge.implicitWidth + 10
                                    implicitHeight: badge.implicitHeight + 4
                                    Text {
                                        id: badge
                                        anchors.centerIn: parent
                                        text: modelData.ok ? "OK" : "ОШИБКА"
                                        font.pixelSize: 11
                                        font.bold: true
                                        color: modelData.ok ? "#1e8449" : "#c0392b"
                                    }
                                }
                            }

                            RowLayout {
                                Layout.alignment: Qt.AlignHCenter
                                spacing: 14

                                Column {
                                    spacing: 2
                                    Rectangle {
                                        width: 58
                                        height: 114
                                        color: "#ffffff"
                                        border.color: "#95a5a6"
                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 1
                                            source: modelData.inputImage
                                            smooth: false
                                            fillMode: Image.PreserveAspectFit
                                        }
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "Вход"
                                        font.pixelSize: 11
                                        color: "#576574"
                                    }
                                }

                                Text {
                                    text: "→"
                                    font.pixelSize: 20
                                    font.bold: true
                                    color: "#7f8c8d"
                                    Layout.alignment: Qt.AlignVCenter
                                }

                                Column {
                                    spacing: 2
                                    Rectangle {
                                        width: 58
                                        height: 114
                                        color: "#ffffff"
                                        border.color: "#95a5a6"
                                        Image {
                                            anchors.fill: parent
                                            anchors.margins: 1
                                            source: modelData.outputImage
                                            smooth: false
                                            fillMode: Image.PreserveAspectFit
                                        }
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "Выход"
                                        font.pixelSize: 11
                                        color: "#576574"
                                    }
                                }
                            }

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: "→ \"" + modelData.predictedLabel
                                      + "\" | итер.: " + modelData.iterations
                                      + " | до: " + modelData.distBefore
                                      + ", после: " + modelData.distAfter
                                font.pixelSize: 11
                                color: "#34495e"
                            }
                        }
                    }
                }
            }
        }
    }
}
