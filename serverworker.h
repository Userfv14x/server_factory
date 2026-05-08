// serverworker.h
#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QTcpSocket>

class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(const QString &host, quint16 port, QObject *parent = nullptr);
    ~ServerWorker();

public slots:
    void sendData(const QByteArray &data);    // вход от PacketWorker

signals:
    void error(const QString &message);

private:
    QTcpSocket *m_socket;
    QString m_host;
    quint16 m_port;
};

#endif // SERVERWORKER_H