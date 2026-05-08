// sessionfactory.h
#ifndef SESSIONFACTORY_H
#define SESSIONFACTORY_H

#include <QObject>
#include <QList>
#include <QThread>
#include "socketworker.h"
#include "packateworker.h"
#include "serverworker.h"

class SessionFactory : public QObject
{
    Q_OBJECT
public:
    explicit SessionFactory(const QString &backendHost, quint16 backendPort,
                            int packetWorkersCount = QThread::idealThreadCount(),
                            QObject *parent = nullptr);
    ~SessionFactory();

    // Вызывается при новом входящем соединении (QTcpServer::nextPendingConnection)
    void handleNewConnection(qintptr socketDescriptor);

private slots:
    void onSocketDisconnected();

private:
    QList<QThread*> m_socketThreads;           // потоки для сокетов
    QList<SocketWorker*> m_socketWorkers;      // список активных сокетов

    QList<QThread*> m_packetThreads;           // потоки для обработчиков пакетов
    QList<PacketWorker*> m_packetWorkers;      // пул обработчиков пакетов (фиксированный размер)

    QList<QThread*> m_serverThreads;           // список потоков для серверных обработчиков (всегда 1)
    QList<ServerWorker*> m_serverWorkers;      // список серверных обработчиков (всегда 1)

    int m_nextPacketWorkerIndex;               // для round-robin

    QString m_backendHost;
    quint16 m_backendPort;
    int m_packetWorkersCount;
};

#endif // SESSIONFACTORY_H