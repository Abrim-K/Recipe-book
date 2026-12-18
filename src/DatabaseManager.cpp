#include "DatabaseManager.h"
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

bool DatabaseManager::open(const QString &databasePath)
{
    QDir().mkpath(QFileInfo(databasePath).absolutePath());
    auto db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(databasePath);
    if (!db.open())
        return false;
    return createSchema();
}

bool DatabaseManager::createSchema()
{
    QSqlQuery query;
    return query.exec("CREATE TABLE IF NOT EXISTS recipes ("
                      "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "title TEXT NOT NULL,"
                      "ingredients TEXT NOT NULL,"
                      "steps TEXT NOT NULL,"
                      "category TEXT,"
                      "photo_path TEXT)");
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::database().isOpen();
}

bool DatabaseManager::seedDefaultRecipes()
{
    QSqlQuery countQuery("SELECT COUNT(*) FROM recipes");
    if (!countQuery.next())
        return false;
    if (countQuery.value(0).toInt() > 0)
        return true;

    const struct RecipeSeed {
        const char *title;
        const char *ingredients;
        const char *steps;
        const char *category;
    } recipes[] = {
        {"Борщ", "Свёкла\nКапуста\nКартофель\nМясо\nЛук\nМорковь", "Сварить бульон.\nНарезать и обжарить овощи.\nДобавить овощи в бульон и варить до готовности.", "Супы"},
        {"Паста Карбонара", "Спагетти\nБекон\nЯйца\nПармезан\nЧёрный перец", "Отварить пасту.\nОбжарить бекон.\nСмешать яйца с сыром и добавить к пасте.", "Основные блюда"},
        {"Омлет с сыром", "Яйца\nМолоко\nСыр\nСоль\nМасло", "Взбить яйца с молоком.\nДобавить сыр.\nЖарить омлет на сковороде до готовности.", "Завтраки"},
        {"Греческий салат", "Помидоры\nОгурцы\nПерец\nСыр фета\nОливки\nОливковое масло", "Нарезать овощи.\nДобавить фету и оливки.\nЗаправить маслом и перемешать.", "Салаты"},
        {"Курица запечённая", "Куриные голени\nКартофель\nЧеснок\nРастительное масло\nСпеции", "Замариновать курицу.\nВыложить с картофелем на противень.\nЗапекать до готовности.", "Основные блюда"},
        {"Овсяная каша", "Овсяные хлопья\nМолоко\nСоль\nСахар\nЯгоды", "Добавить хлопья в молоко.\nВарить помешивая.\nПодавать с ягодами.", "Завтраки"},
        {"Сырники", "Творог\nЯйцо\nМука\nСахар\nРастительное масло", "Смешать творог с яйцом и мукой.\nСформировать сырники.\nОбжарить с двух сторон.", "Завтраки"},
        {"Овощное рагу", "Баклажан\nКабачок\nПерец\nПомидоры\nЛук\nЧеснок", "Нарезать овощи.\nОбжарить лук и чеснок.\nДобавить овощи и тушить до мягкости.", "Основные блюда"},
        {"Шоколадный брауни", "Шоколад\nСливочное масло\nЯйца\nСахар\nМука\nКакао", "Растопить шоколад с маслом.\nДобавить яйца и сухие ингредиенты.\nВыпекать до готовности.", "Десерты"},
        {"Лимонад домашний", "Лимоны\nВода\nСахар\nЛёд\nМята", "Выжать сок лимонов.\nРастворить сахар в воде.\nСмешать лимонный сок, воду и лёд.", "Напитки"}
    };

    QSqlDatabase::database().transaction();
    for (const RecipeSeed &recipe : recipes) {
        if (!addRecipe(QString::fromUtf8(recipe.title),
                        QString::fromUtf8(recipe.ingredients),
                        QString::fromUtf8(recipe.steps),
                        QString::fromUtf8(recipe.category), "")) {
            QSqlDatabase::database().rollback();
            return false;
        }
    }
    return QSqlDatabase::database().commit();
}

bool DatabaseManager::addRecipe(const QString &title, const QString &ingredients,
                                const QString &steps, const QString &category,
                                const QString &photoPath)
{
    QSqlQuery query;
    query.prepare("INSERT INTO recipes(title,ingredients,steps,category,photo_path) "
                  "VALUES(?,?,?,?,?)");
    query.addBindValue(title); query.addBindValue(ingredients); query.addBindValue(steps);
    query.addBindValue(category); query.addBindValue(photoPath);
    return query.exec();
}

bool DatabaseManager::updateRecipe(int id, const QString &title, const QString &ingredients,
                                   const QString &steps, const QString &category,
                                   const QString &photoPath)
{
    QSqlQuery query;
    query.prepare("UPDATE recipes SET title=?,ingredients=?,steps=?,category=?,photo_path=? WHERE id=?");
    query.addBindValue(title); query.addBindValue(ingredients); query.addBindValue(steps);
    query.addBindValue(category); query.addBindValue(photoPath); query.addBindValue(id);
    return query.exec();
}

bool DatabaseManager::removeRecipe(int id)
{
    QSqlQuery query;
    query.prepare("DELETE FROM recipes WHERE id=?");
    query.addBindValue(id);
    return query.exec();
}

QJsonArray DatabaseManager::recipes() const
{
    QJsonArray result;
    QSqlQuery query("SELECT title,ingredients,steps,category,photo_path FROM recipes");
    while (query.next()) {
        QJsonObject item;
        item["title"] = query.value(0).toString();
        item["ingredients"] = query.value(1).toString();
        item["steps"] = query.value(2).toString();
        item["category"] = query.value(3).toString();
        item["photo_path"] = query.value(4).toString();
        result.append(item);
    }
    return result;
}

bool DatabaseManager::exportJson(const QString &fileName) const
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    file.write(QJsonDocument(recipes()).toJson(QJsonDocument::Indented));
    return true;
}

bool DatabaseManager::importJson(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray())
        return false;
    for (const QJsonValue &value : document.array()) {
        const QJsonObject item = value.toObject();
        addRecipe(item["title"].toString(), item["ingredients"].toString(),
                  item["steps"].toString(), item["category"].toString(),
                  item["photo_path"].toString());
    }
    return true;
}

bool DatabaseManager::exportCsv(const QString &fileName) const
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    QTextStream stream(&file);
    stream << "title;ingredients;steps;category;photo_path\n";
    for (const QJsonValue &value : recipes()) {
        const QJsonObject item = value.toObject();
        stream << '"' << item["title"].toString().replace('"', "\"\"") << "\";"
               << '"' << item["ingredients"].toString().replace('"', "\"\"") << "\";"
               << '"' << item["steps"].toString().replace('"', "\"\"") << "\";"
               << '"' << item["category"].toString().replace('"', "\"\"") << "\";"
               << '"' << item["photo_path"].toString().replace('"', "\"\"") << "\"\n";
    }
    return true;
}
