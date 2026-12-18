#include "MainWindow.h"
#include "RecipeModel.h"
#include "DatabaseManager.h"
#include "RecipeDialog.h"
#include "RecipeChart.h"
#include "RecipeService.h"
#include "JsonImportWorker.h"
#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenuBar>
#include <QMessageBox>
#include <QSettings>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>
#include <QStandardPaths>
#include <QDir>
#include <QCloseEvent>
#include <QThread>
#include <QJsonObject>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_model(new RecipeModel(this)),
      m_database(new DatabaseManager(this))
{
    setupUi();
    setupActions();
    loadSettings();
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    if (m_database->open(dir + "/recipes.sqlite")) {
        m_database->seedDefaultRecipes();
        m_model->refresh();
        refreshChart();
    } else {
        statusBar()->showMessage(tr("Не удалось открыть базу данных"), 5000);
    }
}

void MainWindow::setupUi()
{
    setWindowTitle(tr("Кулинарная книга"));
    resize(1100, 700);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setColumnHidden(3, true);
    m_table->setColumnHidden(5, true);
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Поиск по названию или ингредиентам"));
    m_search->setClearButtonEnabled(true);
    m_chart = new RecipeChart(this);
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->addWidget(m_search);
    layout->addWidget(m_table);
    layout->addWidget(m_chart);
    setCentralWidget(central);
    statusBar()->showMessage(tr("Готово"));
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::filterRecipes);
}

void MainWindow::setupActions()
{
    auto *fileMenu = menuBar()->addMenu(tr("&Файл"));
    auto *recipeMenu = menuBar()->addMenu(tr("&Рецепты"));
    auto *helpMenu = menuBar()->addMenu(tr("&Справка"));
    auto *add = recipeMenu->addAction(tr("Добавить"));
    add->setShortcut(QKeySequence::New);
    auto *save = fileMenu->addAction(tr("Сохранить экспорт"));
    save->setShortcut(QKeySequence::Save);
    auto *search = fileMenu->addAction(tr("Поиск"));
    search->setShortcut(QKeySequence::Find);
    auto *edit = recipeMenu->addAction(tr("Редактировать"));
    auto *remove = recipeMenu->addAction(tr("Удалить"));
    remove->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    auto *import = fileMenu->addAction(tr("Импорт JSON"));
    auto *api = recipeMenu->addAction(tr("Получить рецепт из API"));
    auto *theme = helpMenu->addAction(tr("Переключить тему"));
    connect(add, &QAction::triggered, this, &MainWindow::addRecipe);
    connect(edit, &QAction::triggered, this, &MainWindow::editRecipe);
    connect(remove, &QAction::triggered, this, &MainWindow::removeRecipe);
    connect(save, &QAction::triggered, this, &MainWindow::exportData);
    connect(import, &QAction::triggered, this, &MainWindow::importData);
    connect(search, &QAction::triggered, m_search, qOverload<>(&QWidget::setFocus));
    connect(api, &QAction::triggered, this, &MainWindow::fetchApiRecipe);
    connect(theme, &QAction::triggered, this, [this]() {
        static bool dark = false;
        dark = !dark;
        qApp->setStyleSheet(dark ? "QMainWindow,QDialog {background:#263238;color:#eceff1}"
                                  " QTableView {background:#37474f;color:white}"
                                  " QLineEdit,QTextEdit {background:#455a64;color:white}"
                                : "");
    });
    auto *toolbar = addToolBar(tr("Основная"));
    toolbar->addAction(add);
    toolbar->addAction(edit);
    toolbar->addAction(remove);
}

void MainWindow::loadSettings()
{
    QSettings settings;
    resize(settings.value("window/size", size()).toSize());
    move(settings.value("window/pos", pos()).toPoint());
}

void MainWindow::saveSettings()
{
    QSettings settings;
    settings.setValue("window/size", size());
    settings.setValue("window/pos", pos());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::addRecipe()
{
    RecipeDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) return;
    if (!m_database->addRecipe(dialog.title(), dialog.ingredients(), dialog.steps(),
                                dialog.category(), dialog.photo()))
        QMessageBox::warning(this, tr("Ошибка"), tr("Не удалось добавить рецепт"));
    m_model->refresh();
    refreshChart();
}

void MainWindow::editRecipe()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) return;
    const int row = index.row();
    const int id = m_model->data(m_model->index(row, 0)).toInt();
    RecipeDialog dialog(this);
    dialog.setValues(m_model->data(m_model->index(row, 1)).toString(),
                     m_model->data(m_model->index(row, 2)).toString(),
                     m_model->data(m_model->index(row, 3)).toString(),
                     m_model->data(m_model->index(row, 4)).toString(),
                     m_model->data(m_model->index(row, 5)).toString());
    if (dialog.exec() != QDialog::Accepted) return;
    m_database->updateRecipe(id, dialog.title(), dialog.ingredients(), dialog.steps(),
                             dialog.category(), dialog.photo());
    m_model->refresh();
    refreshChart();
}

void MainWindow::removeRecipe()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) return;
    if (QMessageBox::question(this, tr("Удаление"), tr("Удалить выбранный рецепт?"))
        != QMessageBox::Yes) return;
    m_database->removeRecipe(m_model->data(m_model->index(index.row(), 0)).toInt());
    m_model->refresh();
    refreshChart();
}

void MainWindow::filterRecipes()
{
    const QString value = m_search->text().replace("'", "''");
    m_model->setQuery("SELECT id,title,ingredients,steps,category,photo_path FROM recipes "
                      "WHERE title LIKE '%" + value + "%' OR ingredients LIKE '%" + value +
                      "%' ORDER BY title COLLATE NOCASE");
}

void MainWindow::exportData()
{
    const QString file = QFileDialog::getSaveFileName(this, tr("Экспорт"), {},
                                                      tr("JSON (*.json);;CSV (*.csv)"));
    if (file.isEmpty()) return;
    bool ok = file.endsWith(".csv", Qt::CaseInsensitive)
                  ? m_database->exportCsv(file) : m_database->exportJson(file);
    statusBar()->showMessage(ok ? tr("Экспорт выполнен") : tr("Ошибка экспорта"), 3000);
}

void MainWindow::importData()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Импорт JSON"), {},
                                                      tr("JSON (*.json)"));
    if (file.isEmpty()) return;
    auto *thread = new QThread(this);
    auto *worker = new JsonImportWorker;
    worker->moveToThread(thread);
    connect(thread, &QThread::started, worker, [worker, file]() { worker->start(file); });
    connect(worker, &JsonImportWorker::parsed, this, [this, worker, thread](const QJsonArray &items) {
        for (const QJsonValue &value : items) {
            const QJsonObject item = value.toObject();
            m_database->addRecipe(item["title"].toString(), item["ingredients"].toString(),
                                  item["steps"].toString(), item["category"].toString(),
                                  item["photo_path"].toString());
        }
        m_model->refresh();
        refreshChart();
        statusBar()->showMessage(tr("Импорт выполнен"), 3000);
        worker->deleteLater();
        thread->quit();
    });
    connect(worker, &JsonImportWorker::failed, this, [this, worker, thread](const QString &error) {
        QMessageBox::warning(this, tr("Импорт"), error);
        worker->deleteLater();
        thread->quit();
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
}

void MainWindow::fetchApiRecipe()
{
    auto *service = new RecipeService(this);
    connect(service, &RecipeService::recipeFetched, this,
            [this, service](const QString &title, const QString &ingredients) {
        RecipeDialog dialog(this);
        dialog.setValues(title, ingredients, "", "API", "");
        if (dialog.exec() == QDialog::Accepted)
            m_database->addRecipe(dialog.title(), dialog.ingredients(), dialog.steps(),
                                  dialog.category(), dialog.photo());
        m_model->refresh();
        refreshChart();
        service->deleteLater();
    });
    connect(service, &RecipeService::failed, this, [this, service](const QString &error) {
        QMessageBox::warning(this, tr("Сеть"), error);
        service->deleteLater();
    });
    service->fetchRandom();
}

void MainWindow::refreshChart()
{
    QMap<QString,int> counts;
    QSqlQuery query("SELECT COALESCE(NULLIF(category,''),'Без категории'), COUNT(*) FROM recipes GROUP BY category");
    while (query.next()) counts[query.value(0).toString()] = query.value(1).toInt();
    m_chart->setCategoryCounts(counts);
}
