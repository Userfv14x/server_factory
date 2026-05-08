// socketworker.h
#ifndef SOCKETWORKER_H
#define SOCKETWORKER_H

#include <QObject>
#include <QTcpSocket>

class SocketWorker : public QObject
{
    Q_OBJECT
public:
    explicit SocketWorker(qintptr socketDescriptor, QObject *parent = nullptr);
    ~SocketWorker();

signals:
    void dataReceived(const QByteArray &data);   // отправляется обработчику пакетов
    void disconnected();                         // сигнал для фабрики (удалить этот сокет)

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket;
    qintptr m_descriptor;
};

#endif // SOCKETWORKER_H