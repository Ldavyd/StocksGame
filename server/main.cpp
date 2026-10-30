#include <QCoreApplication>
#include "TradeServer.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    TradeServer server(12345);

    return app.exec();
}