// socketworker.cpp
#include "socketworker.h"
#include <QDebug>

SocketWorker::SocketWorker(qintptr socketDescriptor, QObject *parent)
    : QObject(parent), m_descriptor(socketDescriptor)
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(m_descriptor)) {
        emit disconnected();
        return;
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &SocketWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &SocketWorker::onDisconnected);
}

SocketWorker::~SocketWorker()
{
    qDebug() << "SocketWorker destroyed";
}

void SocketWorker::onReadyRead()
{
    QByteArray data = m_socket->readAll();
    emit dataReceived(data);
}

void SocketWorker::onDisconnected()
{
    emit disconnected();
    m_socket->deleteLater();
}