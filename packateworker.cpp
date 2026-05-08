// packetworker.cpp
#include "packateworker.h"

PacketWorker::PacketWorker(QObject *parent) : QObject(parent) {}

void PacketWorker::processData(const QByteArray &rawData)
{
    // Здесь выполняется реальная обработка пакета
    QByteArray processed = "PROCESSED:" + rawData;
    emit dataProcessed(processed);
}