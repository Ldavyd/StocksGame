import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root
    color: "#1E293B"
    radius: 8
    clip: true

    property string symbol: ""
    property var pricePoints: []
    property double currentPrice: (pricePoints.length > 0) ? pricePoints[pricePoints.length - 1] : 0.0
    property double startPrice: (pricePoints.length > 0) ? pricePoints[0] : 0.0
    property double changePercent: startPrice > 0 ? ((currentPrice - startPrice) / startPrice) * 100.0 : 0.0
    property bool isPositive: currentPrice >= startPrice

    function repaint() {
        chartCanvas.requestPaint();
    }

    onPricePointsChanged: chartCanvas.requestPaint()
    onSymbolChanged: chartCanvas.requestPaint()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 10

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Text {
                text: root.symbol + " / $"
                color: "#F8FAFC"
                font.pixelSize: 16
                font.bold: true
            }

            Text {
                text: "$" + root.currentPrice.toFixed(2)
                color: root.isPositive ? "#10B981" : "#EF4444"
                font.pixelSize: 16
                font.bold: true
                font.family: "Courier"
            }

            Rectangle {
                width: percentageId.implicitWidth + 12
                height: 22
                radius: 4
                color: root.isPositive ? "#064E3B" : "#7F1D1D"

                Text {
                    id: percentageId
                    anchors.centerIn: parent
                    text: (root.isPositive ? "+" : "") + root.changePercent.toFixed(2) + "%"
                    color: root.isPositive ? "#10B981" : "#EF4444"
                    font.pixelSize: 11
                    font.bold: true
                    font.family: "Courier"
                }
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "LIVE TICK (" + root.pricePoints.length + " pts)"
                color: "#64748B"
                font.pixelSize: 11
                font.bold: true
            }
        }

        Canvas {
            id: chartCanvas
            Layout.fillWidth: true
            Layout.fillHeight: true

            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()

            Text {
                anchors.centerIn: parent
                visible: !root.pricePoints ||root.pricePoints.length === 0
                text: "Waiting for market prices"
                font.italic: true
            }

            onPaint: {
                var context = getContext("2d");
                context.clearRect(0, 0, width, height);

                if (width <= 0 || height <= 0) return;

                var pp = root.pricePoints;
                if (!pp || pp.length === 0) return;

                var padLeft = 10;
                var padRight = 65;
                var padTop = 16;
                var padBottom = 16;

                var plotW = width - padLeft - padRight;
                var plotH = height - padTop - padBottom;
                if (plotW <= 10 || plotH <= 10) return;

                var minP = pp[0];
                var maxP = pp[0];
                for (var i = 1; i < pp.length; i++) {
                    if (pp[i] < minP) minP = pp[i];
                    if (pp[i] > maxP) maxP = pp[i];
                }

                var spread = maxP - minP;
                if (spread < 0.2) {
                    var margin = Math.max(0.5, maxP * 0.01);
                    minP -= margin;
                    maxP += margin;
                } else {
                    minP -= spread * 0.12;
                    maxP += spread * 0.12;
                }

                var range = maxP - minP;

                function getY(price) {
                    return padTop + plotH - ((price - minP) / range) * plotH;
                }

                var gridLines = 4;
                context.font = "11px Courier";
                context.textAlign = "left";
                context.textBaseline = "middle";

                for (var g = 0; g <= gridLines; g++) {
                    var y = padTop + (g / gridLines) * plotH;

                    context.beginPath();
                    context.strokeStyle = "#334155";
                    context.lineWidth = 1;
                    context.setLineDash([3, 3]);
                    context.moveTo(padLeft, y);
                    context.lineTo(padLeft + plotW, y);
                    context.stroke();

                    context.fillStyle = "#64748B";
                    context.fillText("$" + (maxP - (g / gridLines) * range).toFixed(2), padLeft + plotW + 8, y);
                }
                context.setLineDash([]);

                var lineColor = root.isPositive ? "#10B981" : "#EF4444";

                if (pp.length === 1) {
                    var singleY = getY(pp[0]);
                    context.beginPath();
                    context.strokeStyle = lineColor;
                    context.lineWidth = 2;
                    context.moveTo(padLeft, singleY);
                    context.lineTo(padLeft + plotW, singleY);
                    context.stroke();
                    return;
                }

                var stepX = plotW / (pp.length - 1);

                var gradient = context.createLinearGradient(0, padTop, 0, padTop + plotH);
                if (root.isPositive) {
                    gradient.addColorStop(0, "#DB10B981");
                    gradient.addColorStop(1, "transparent");
                } else {
                    gradient.addColorStop(0, "#DBEF4444");
                    gradient.addColorStop(1, "transparent");
                }

                context.beginPath();
                context.moveTo(padLeft, padTop + plotH);
                for (var j = 0; j < pp.length; j++) {
                    context.lineTo(padLeft + j * stepX, getY(pp[j]));
                }
                context.lineTo(padLeft + (pp.length - 1) * stepX, padTop + plotH);
                context.closePath();
                context.fillStyle = gradient;
                context.fill();

                context.beginPath();
                context.strokeStyle = lineColor;
                context.lineWidth = 2.5;
                context.lineJoin = "round";
                context.lineCap = "round";

                for (var k = 0; k < pp.length; k++) {
                    var px = padLeft + k * stepX;
                    var py = getY(pp[k]);
                    if (k === 0) context.moveTo(px, py);
                    else context.lineTo(px, py);
                }
                context.stroke();

                var lastX = padLeft + (pp.length - 1) * stepX;
                var lastY = getY(pp[pp.length - 1]);

                context.beginPath();
                context.strokeStyle = lineColor;
                context.lineWidth = 1;
                context.setLineDash([2, 2]);
                context.moveTo(lastX, lastY);
                context.lineTo(padLeft + plotW, lastY);
                context.stroke();
                context.setLineDash([]);

                context.beginPath();
                context.arc(lastX, lastY, 4.5, 0, Math.PI * 2);
                context.fillStyle = lineColor;
                context.fill();
                context.strokeStyle = "#0F172A";
                context.lineWidth = 1.5;
                context.stroke();
            }
        }
    }
}