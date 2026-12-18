#pragma once
#include <QObject>
#include <QNetworkReply>
class RecipeService : public QObject
{
    Q_OBJECT
public:
    explicit RecipeService(QObject *parent = nullptr);
    void fetchRandom();
signals:
    void recipeFetched(const QString &title, const QString &ingredients);
    void failed(const QString &message);
};
