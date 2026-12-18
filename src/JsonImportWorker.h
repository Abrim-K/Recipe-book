#pragma once
#include <QObject>
#include <QJsonArray>

class JsonImportWorker : public QObject
{
    Q_OBJECT
public:
    explicit JsonImportWorker(QObject *parent = nullptr);
    void start(const QString &fileName);
signals:
    void parsed(const QJsonArray &items);
    void failed(const QString &message);
};
