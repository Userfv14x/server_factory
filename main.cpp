#include <QCoreApplication>
#include <QTcpServer>
#include "sessionfactory.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // Адрес и порт внешнего сервера, куда будут отправляться обработанные данные
    SessionFactory factory("127.0.0.1", 9000, 4); // 4 пакетных обработчика

    QTcpServer server;
    if (!server.listen(QHostAddress::Any, 8080)) {
        qCritical() << "Cannot start server:" << server.errorString();
        return 1;
    }

    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        while (server.hasPendingConnections()) {
            QTcpSocket *socket = server.nextPendingConnection();
            qintptr descriptor = socket->socketDescriptor();
            delete socket; // дескриптор перехвачен, QTcpSocket больше не нужен
            factory.handleNewConnection(descriptor);
        }
    });

    qDebug() << "Main server listening on port 8080";
    return a.exec();
}