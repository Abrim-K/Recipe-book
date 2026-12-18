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
#include <QTabWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QDialog>
#include <QTextEdit>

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
        refreshCategories();
    } else {
        statusBar()->showMessage(tr("Не удалось открыть базу данных"), 5000);
    }
}

void MainWindow::setupUi()
{
    setWindowTitle(tr("Кулинарная книга"));
    resize(1180, 760);
    qApp->setStyleSheet(
        "QMainWindow { background: #f4f1eb; }"
        "QTabWidget::pane { border: 1px solid #ded8cd; background: #fff; }"
        "QTabBar::tab { background: #eeeae3; color: #50483e; padding: 10px 20px; "
        "border-top-left-radius: 8px; border-top-right-radius: 8px; margin-right: 3px; }"
        "QTabBar::tab:selected { background: #fff; color: #b85c38; font-weight: bold; }"
        "QTableView { background: white; alternate-background-color: #faf8f4; "
        "gridline-color: #ece7de; selection-background-color: #dcebd8; "
        "selection-color: #263226; }"
        "QHeaderView::section { background: #596d56; color: white; padding: 7px; border: none; }"
        "QLineEdit, QComboBox { padding: 7px; border: 1px solid #cfc8bb; border-radius: 6px; background: white; }"
        "QPushButton { background: #b85c38; color: white; border: none; border-radius: 7px; padding: 9px 14px; }"
        "QPushButton:hover { background: #985033; }"
        "QPushButton#secondary { background: #596d56; }"
        "QToolBar { background: #fff; spacing: 6px; }");

    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setAlternatingRowColors(true);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->setColumnHidden(3, true);
    m_table->setColumnHidden(5, true);

    m_managementTable = new QTableView(this);
    m_managementTable->setModel(m_model);
    m_managementTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_managementTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_managementTable->setAlternatingRowColors(true);
    m_managementTable->horizontalHeader()->setStretchLastSection(true);
    m_managementTable->verticalHeader()->setDefaultSectionSize(34);
    m_managementTable->setColumnHidden(3, true);
    m_managementTable->setColumnHidden(5, true);

    m_tabs = new QTabWidget(this);

    auto *catalogPage = new QWidget(m_tabs);
    auto *catalogLayout = new QVBoxLayout(catalogPage);
    auto *catalogTitle = new QLabel(tr("Все рецепты"), catalogPage);
    QFont titleFont = catalogTitle->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    catalogTitle->setFont(titleFont);
    catalogTitle->setStyleSheet("color:#3e493d;");

    m_search = new QLineEdit(catalogPage);
    m_search->setPlaceholderText(tr("Поиск по названию или ингредиентам"));
    m_search->setClearButtonEnabled(true);
    m_categoryFilter = new QComboBox(catalogPage);
    m_categoryFilter->addItem(tr("Все категории"));

    auto *filters = new QWidget(catalogPage);
    auto *filtersLayout = new QHBoxLayout(filters);
    filtersLayout->setContentsMargins(0, 0, 0, 0);
    filtersLayout->addWidget(m_search, 1);
    filtersLayout->addWidget(m_categoryFilter);
    catalogLayout->addWidget(catalogTitle);
    catalogLayout->addWidget(filters);
    catalogLayout->addWidget(m_table);

    auto *managementPage = new QWidget(m_tabs);
    auto *managementLayout = new QVBoxLayout(managementPage);
    auto *managementTitle = new QLabel(tr("Управление рецептами"), managementPage);
    managementTitle->setFont(titleFont);
    managementTitle->setStyleSheet("color:#3e493d;");
    auto *managementButtons = new QWidget(managementPage);
    auto *managementButtonsLayout = new QHBoxLayout(managementButtons);
    managementButtonsLayout->setContentsMargins(0, 0, 0, 0);
    auto *addButton = new QPushButton(tr("Добавить"), managementButtons);
    auto *editButton = new QPushButton(tr("Редактировать"), managementButtons);
    editButton->setObjectName("secondary");
    auto *deleteButton = new QPushButton(tr("Удалить"), managementButtons);
    managementButtonsLayout->addWidget(addButton);
    managementButtonsLayout->addWidget(editButton);
    managementButtonsLayout->addWidget(deleteButton);
    managementButtonsLayout->addStretch();
    managementLayout->addWidget(managementTitle);
    managementLayout->addWidget(managementButtons);
    managementLayout->addWidget(m_managementTable);

    auto *statsPage = new QWidget(m_tabs);
    auto *statsLayout = new QVBoxLayout(statsPage);
    auto *statsTitle = new QLabel(tr("Статистика коллекции"), statsPage);
    statsTitle->setFont(titleFont);
    statsTitle->setStyleSheet("color:#3e493d;");
    m_chart = new RecipeChart(statsPage);
    statsLayout->addWidget(statsTitle);
    statsLayout->addWidget(m_chart);

    m_tabs->addTab(catalogPage, tr("Рецепты"));
    m_tabs->addTab(managementPage, tr("Управление"));
    m_tabs->addTab(statsPage, tr("Статистика"));
    setCentralWidget(m_tabs);

    statusBar()->showMessage(tr("Готово"));
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::filterRecipes);
    connect(m_categoryFilter, &QComboBox::currentTextChanged, this, &MainWindow::filterRecipes);
    connect(m_table, &QTableView::clicked, this, &MainWindow::openRecipe);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRecipe);
    connect(editButton, &QPushButton::clicked, this, &MainWindow::editRecipe);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::removeRecipe);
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
    refreshCategories();
}

void MainWindow::editRecipe()
{
    QTableView *activeTable = m_tabs && m_tabs->currentIndex() == 1
                                  ? m_managementTable : m_table;
    const QModelIndex index = activeTable->currentIndex();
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
    refreshCategories();
}

void MainWindow::removeRecipe()
{
    QTableView *activeTable = m_tabs && m_tabs->currentIndex() == 1
                                  ? m_managementTable : m_table;
    const QModelIndex index = activeTable->currentIndex();
    if (!index.isValid()) return;
    if (QMessageBox::question(this, tr("Удаление"), tr("Удалить выбранный рецепт?"))
        != QMessageBox::Yes) return;
    m_database->removeRecipe(m_model->data(m_model->index(index.row(), 0)).toInt());
    m_model->refresh();
    refreshChart();
    refreshCategories();
}

void MainWindow::filterRecipes()
{
    const QString value = m_search->text().replace("'", "''");
    QString category = m_categoryFilter->currentText();
    QString where = "(title LIKE '%" + value + "%' OR ingredients LIKE '%" + value + "%')";
    if (category != tr("Все категории"))
        where += " AND category = '" + category.replace("'", "''") + "'";
    m_model->setQuery("SELECT id,title,ingredients,steps,category,photo_path FROM recipes "
                      "WHERE " + where + " ORDER BY title COLLATE NOCASE");
}

void MainWindow::openRecipe()
{
    const QModelIndex index = m_table->currentIndex();
    if (!index.isValid()) return;
    const int row = index.row();
    const QString title = m_model->data(m_model->index(row, 1)).toString();
    const QString ingredients = m_model->data(m_model->index(row, 2)).toString();
    const QString steps = m_model->data(m_model->index(row, 3)).toString();
    const QString category = m_model->data(m_model->index(row, 4)).toString();

    QDialog dialog(this);
    dialog.setWindowTitle(title);
    dialog.resize(620, 520);
    auto *layout = new QVBoxLayout(&dialog);
    auto *titleLabel = new QLabel(title, &dialog);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet("color:#b85c38;");
    auto *categoryLabel = new QLabel(tr("Категория: %1").arg(category.isEmpty() ? tr("Не указана") : category), &dialog);
    auto *details = new QTextEdit(&dialog);
    details->setReadOnly(true);
    details->setHtml(tr("<h3>Ингредиенты</h3><p>%1</p><h3>Приготовление</h3><p>%2</p>")
                         .arg(ingredients.toHtmlEscaped().replace("\n", "<br>"),
                              steps.toHtmlEscaped().replace("\n", "<br>")));
    auto *closeButton = new QPushButton(tr("Закрыть"), &dialog);
    layout->addWidget(titleLabel);
    layout->addWidget(categoryLabel);
    layout->addWidget(details);
    layout->addWidget(closeButton);
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

void MainWindow::refreshCategories()
{
    if (!m_categoryFilter) return;
    const QString selected = m_categoryFilter->currentText();
    m_categoryFilter->blockSignals(true);
    m_categoryFilter->clear();
    m_categoryFilter->addItem(tr("Все категории"));
    QSqlQuery query("SELECT DISTINCT category FROM recipes WHERE category IS NOT NULL "
                    "AND TRIM(category) <> '' ORDER BY category");
    while (query.next())
        m_categoryFilter->addItem(query.value(0).toString());
    int index = m_categoryFilter->findText(selected);
    m_categoryFilter->setCurrentIndex(index >= 0 ? index : 0);
    m_categoryFilter->blockSignals(false);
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
        refreshCategories();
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
        refreshCategories();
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
