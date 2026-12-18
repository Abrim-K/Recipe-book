#include "JsonImportWorker.h"
#include <QFile>
#include <QJsonDocument>

JsonImportWorker::JsonImportWorker(QObject *parent) : QObject(parent) {}

void JsonImportWorker::start(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        emit failed(tr("Не удалось открыть файл"));
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) {
        emit failed(tr("Ожидался JSON-массив рецептов"));
        return;
    }
    emit parsed(document.array());
}
