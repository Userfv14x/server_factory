// packetworker.h
#ifndef PACKETWORKER_H
#define PACKETWORKER_H

#include <QObject>

class PacketWorker : public QObject
{
    Q_OBJECT
public:
    explicit PacketWorker(QObject *parent = nullptr);

public slots:
    void processData(const QByteArray &rawData);   // вход от сокета

signals:
    void dataProcessed(const QByteArray &processedData); // выход на сервер
};

#endif // PACKETWORKER_H