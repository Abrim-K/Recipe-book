#pragma once
#include <QObject>
#include <QString>
#include <QVariant>
#include <QJsonArray>

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    bool open(const QString &databasePath);
    bool addRecipe(const QString &title, const QString &ingredients,
                   const QString &steps, const QString &category,
                   const QString &photoPath);
    bool updateRecipe(int id, const QString &title, const QString &ingredients,
                      const QString &steps, const QString &category,
                      const QString &photoPath);
    bool removeRecipe(int id);
    bool exportJson(const QString &fileName) const;
    bool importJson(const QString &fileName);
    bool exportCsv(const QString &fileName) const;
    QJsonArray recipes() const;
    bool isOpen() const;
    bool seedDefaultRecipes();
private:
    bool createSchema();
};
