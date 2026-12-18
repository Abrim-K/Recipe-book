#include <QtTest>
#include "DatabaseManager.h"
#include <QStandardPaths>
#include <QTemporaryDir>

class DatabaseTest : public QObject
{
    Q_OBJECT
private slots:
    void addAndRemoveRecipe();
};

void DatabaseTest::addAndRemoveRecipe()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    DatabaseManager database;
    QVERIFY(database.open(dir.filePath("test.sqlite")));
    QVERIFY(database.addRecipe("Тестовый суп", "вода\nсоль", "Сварить", "Супы", ""));
    const auto items = database.recipes();
    QCOMPARE(items.size(), 1);
    QVERIFY(database.exportJson(dir.filePath("recipes.json")));
    QVERIFY(database.exportCsv(dir.filePath("recipes.csv")));
}

QTEST_MAIN(DatabaseTest)
#include "test_database.moc"
