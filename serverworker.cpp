// serverworker.cpp
#include "serverworker.h"
#include <QDebug>

ServerWorker::ServerWorker(const QString &host, quint16 port, QObject *parent)
    : QObject(parent), m_host(host), m_port(port)
{
    m_socket = new QTcpSocket(this);
    m_socket->connectToHost(m_host, m_port);
}

ServerWorker::~ServerWorker()
{
    m_socket->disconnectFromHost();
    qDebug() << "ServerWorker destroyed";
}

void ServerWorker::sendData(const QByteArray &data)
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->write(data + "\n");
    } else {
        emit error("Backend server not connected");
    }
}