// sessionfactory.cpp
#include "sessionfactory.h"
#include <QDebug>

SessionFactory::SessionFactory(const QString &backendHost, quint16 backendPort,
                               int packetWorkersCount, QObject *parent)
    : QObject(parent),
    m_nextPacketWorkerIndex(0),
    m_backendHost(backendHost),
    m_backendPort(backendPort),
    m_packetWorkersCount(packetWorkersCount)
{
    // 1. Создаём пул PacketWorker, каждый в своём потоке
    for (int i = 0; i < m_packetWorkersCount; ++i) {
        QThread *thread = new QThread(this);
        PacketWorker *worker = new PacketWorker(nullptr); // без родителя, чтобы переместить в поток
        worker->moveToThread(thread);

        m_packetThreads.append(thread);
        m_packetWorkers.append(worker);

        connect(thread, &QThread::finished, worker, &QObject::deleteLater);
        thread->start();
    }

    // 2. Создаём один ServerWorker (тоже в своём потоке)
    QThread *serverThread = new QThread(this);
    ServerWorker *serverWorker = new ServerWorker(m_backendHost, m_backendPort, nullptr);
    serverWorker->moveToThread(serverThread);
    m_serverThreads.append(serverThread);
    m_serverWorkers.append(serverWorker);

    connect(serverThread, &QThread::finished, serverWorker, &QObject::deleteLater);
    serverThread->start();

    // 3. Связываем каждого PacketWorker с единственным ServerWorker
    //    (сигнал dataProcessed -> слот sendData)
    for (PacketWorker *pWorker : m_packetWorkers) {
        connect(pWorker, &PacketWorker::dataProcessed,
                serverWorker, &ServerWorker::sendData);
    }

    qDebug() << "Factory initialized with" << m_packetWorkersCount << "PacketWorkers and 1 ServerWorker";
}

SessionFactory::~SessionFactory()
{
    // Остановка всех потоков (в обратном порядке для аккуратности)
    for (QThread *t : m_packetThreads) {
        t->quit();
        t->wait();
    }
    for (QThread *t : m_serverThreads) {
        t->quit();
        t->wait();
    }
    // Сокетные потоки остановим в onSocketDisconnected, но на всякий случай
    for (QThread *t : m_socketThreads) {
        if (t->isRunning()) {
            t->quit();
            t->wait();
        }
    }
}

void SessionFactory::handleNewConnection(qintptr socketDescriptor)
{
    // Создаём SocketWorker в новом потоке
    QThread *socketThread = new QThread(this);
    SocketWorker *socketWorker = new SocketWorker(socketDescriptor, nullptr);
    socketWorker->moveToThread(socketThread);

    // Сохраняем в списки
    m_socketThreads.append(socketThread);
    m_socketWorkers.append(socketWorker);

    // Подключаем сигнал отключения для очистки
    connect(socketWorker, &SocketWorker::disconnected,
            this, &SessionFactory::onSocketDisconnected);

    // Выбираем PacketWorker по round-robin
    PacketWorker *targetPacketWorker = m_packetWorkers[m_nextPacketWorkerIndex];
    m_nextPacketWorkerIndex = (m_nextPacketWorkerIndex + 1) % m_packetWorkersCount;

    // Связываем сигнал сокета с слотом выбранного PacketWorker
    // (автоматически будет поставлен в очередь, т.к. разные потоки)
    connect(socketWorker, &SocketWorker::dataReceived,
            targetPacketWorker, &PacketWorker::processData);

    // Запуск потока сокета
    connect(socketThread, &QThread::started, socketWorker, [=]() {
        qDebug() << "SocketWorker thread started";
    });
    connect(socketThread, &QThread::finished, socketWorker, &QObject::deleteLater);
    connect(socketThread, &QThread::finished, socketThread, &QThread::deleteLater);
    socketThread->start();

    qDebug() << "New socket worker created, assigned to PacketWorker #"
             << m_nextPacketWorkerIndex - 1;
}

void SessionFactory::onSocketDisconnected()
{
    SocketWorker *worker = qobject_cast<SocketWorker*>(sender());
    if (!worker) return;

    // Находим поток, в котором живёт worker
    QThread *thread = worker->thread();

    int idx = m_socketWorkers.indexOf(worker);
    if (idx != -1) {
        m_socketWorkers.removeAt(idx);
        m_socketThreads.removeOne(thread);
    }

    // Останавливаем и удаляем поток
    thread->quit();
    // Поток сам удалится после finished (см. соединение в handleNewConnection)
    qDebug() << "Socket disconnected, worker removed";
}