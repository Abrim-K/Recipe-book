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
#include <QScrollArea>
#include <QFrame>
#include <QPixmap>
#include <QLayoutItem>
#include <QFileInfo>
#include <QGridLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_model(new RecipeModel(this)),
      m_database(new DatabaseManager(this)), m_chart(nullptr)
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
        refreshRecipeCards();
    } else {
        statusBar()->showMessage(tr("Не удалось открыть базу данных"), 5000);
    }
}

void MainWindow::setupUi()
{
    setWindowTitle(tr("Кулинарная книга"));
    resize(1180, 760);
    qApp->setStyleSheet(
        "QMainWindow { background: #a8cf84; }"
        "QTabWidget::pane { border: 1px solid #dde3d8; background: #fff; }"
        "QTabBar::tab { background: #edf1e8; color: #45523f; padding: 10px 22px; "
        "border-top-left-radius: 9px; border-top-right-radius: 9px; margin-right: 4px; }"
        "QTabBar::tab:selected { background: #fff; color: #d16a45; font-weight: bold; }"
        "QTableView { background: white; alternate-background-color: #f8faf6; "
        "gridline-color: #e4e8df; selection-background-color: #dcead7; selection-color: #263226; }"
        "QHeaderView::section { background: #53705a; color: white; padding: 8px; border: none; }"
        "QLineEdit, QComboBox { padding: 8px; border: 1px solid #cdd5c8; border-radius: 8px; background: white; }"
        "QComboBox QAbstractItemView { background: white; color: #263226; selection-background-color: #dcead7; "
        "selection-color: #263226; outline: none; }"
        "QPushButton { background: #d16a45; color: white; border: none; border-radius: 8px; padding: 9px 14px; }"
        "QPushButton#addRecipe { background: #f2c94c; color: #463800; font-weight: bold; }"
        "QPushButton#recipeOpen { background: #67a9d8; }"
        "QPushButton#recipeEdit { background: #e67e22; }"
        "QPushButton#recipeDelete { background: #d9534f; }"
        "QToolBar { background: #fff; spacing: 6px; }");

    auto *root = new QWidget(this);
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(18, 14, 18, 14);
    rootLayout->setSpacing(12);

    auto *catalogTitle = new QLabel(tr("Все рецепты"), root);
    QFont titleFont = catalogTitle->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    catalogTitle->setFont(titleFont);
    catalogTitle->setStyleSheet("color:#34483a;");

    m_search = new QLineEdit(root);
    m_search->setPlaceholderText(tr("Поиск по названию или ингредиентам"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedWidth(360);
    m_search->setFixedHeight(48);
    m_categoryFilter = new QComboBox(root);
    m_categoryFilter->addItem(tr("Все категории"));
    m_categoryFilter->setFixedWidth(180);
    m_categoryFilter->setFixedHeight(48);
    m_categoryFilter->setMaxVisibleItems(12);
    m_categoryFilter->view()->setStyleSheet(
        "QAbstractItemView { background: white; color: #263226; "
        "selection-background-color: #dcead7; selection-color: #263226; outline: none; }"
        "QAbstractItemView::item { padding: 7px; }"
        "QAbstractItemView::item:selected { background: #dcead7; color: #263226; }");
    QPalette comboViewPalette = m_categoryFilter->view()->palette();
    comboViewPalette.setColor(QPalette::Base, Qt::white);
    comboViewPalette.setColor(QPalette::Text, QColor("#263226"));
    comboViewPalette.setColor(QPalette::HighlightedText, QColor("#263226"));
    comboViewPalette.setColor(QPalette::Highlight, QColor("#dcead7"));
    m_categoryFilter->view()->setPalette(comboViewPalette);

    auto *filters = new QWidget(root);
    auto *filtersLayout = new QHBoxLayout(filters);
    filtersLayout->setContentsMargins(0, 0, 18, 0);
    filtersLayout->addWidget(m_search);
    filtersLayout->addWidget(m_categoryFilter);
    filtersLayout->addStretch();
    auto *addButton = new QPushButton(tr("Добавить рецепт"), root);
    addButton->setObjectName("addRecipe");
    addButton->setFixedSize(170, 48);
    filtersLayout->addWidget(addButton);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addRecipe);

    m_recipeCards = new QScrollArea(root);
    m_recipeCards->setWidgetResizable(true);
    m_recipeCards->setFrameShape(QFrame::NoFrame);
    m_recipeCards->setStyleSheet(
        "QScrollArea, QScrollArea::viewport { background:#a8cf84; border:none; }");
    m_recipeCardsContainer = new QWidget(m_recipeCards);
    m_recipeCardsContainer->setAutoFillBackground(true);
    QPalette cardsPalette = m_recipeCardsContainer->palette();
    cardsPalette.setColor(QPalette::Window, QColor("#a8cf84"));
    m_recipeCardsContainer->setPalette(cardsPalette);
    m_recipeCardsLayout = new QGridLayout(m_recipeCardsContainer);
    m_recipeCardsLayout->setContentsMargins(0, 0, 6, 0);
    m_recipeCardsLayout->setSpacing(14);
    m_recipeCardsLayout->setColumnStretch(0, 1);
    m_recipeCardsLayout->setColumnStretch(1, 1);
    m_recipeCardsLayout->setRowStretch(0, 0);
    m_recipeCardsLayout->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_recipeCardsContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    m_recipeCards->setWidget(m_recipeCardsContainer);

    rootLayout->addWidget(catalogTitle);
    rootLayout->addWidget(filters);
    rootLayout->addWidget(m_recipeCards, 2);

    setCentralWidget(root);

    statusBar()->hide();
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::filterRecipes);
    connect(m_categoryFilter, &QComboBox::currentTextChanged, this, &MainWindow::filterRecipes);
    connect(m_categoryFilter, qOverload<int>(&QComboBox::activated), this, [this](int) {
        m_categoryFilter->hidePopup();
    });
}

void MainWindow::setupActions()
{
    auto *fileMenu = menuBar()->addMenu(tr("&Файл"));
    auto *helpMenu = menuBar()->addMenu(tr("&Справка"));
    auto *add = new QAction(tr("Добавить рецепт"), this);
    add->setShortcut(QKeySequence::New);
    addAction(add);
    auto *save = fileMenu->addAction(tr("Сохранить экспорт"));
    save->setShortcut(QKeySequence::Save);
    auto *import = fileMenu->addAction(tr("Импорт JSON"));
    import->setShortcut(QKeySequence("Ctrl+F"));
    auto *commands = helpMenu->addAction(tr("Список команд"));
    connect(add, &QAction::triggered, this, &MainWindow::addRecipe);
    connect(save, &QAction::triggered, this, &MainWindow::exportData);
    connect(import, &QAction::triggered, this, &MainWindow::importData);
    connect(commands, &QAction::triggered, this, [this]() {
        QMessageBox::information(this, tr("Список команд"),
            tr("Ctrl+N — Добавить рецепт\n"
               "Ctrl+S — Сохранить экспорт\n"
               "Ctrl+F — Импорт JSON"));
    });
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
                                dialog.category(), dialog.photo())) {
        QMessageBox::warning(this, tr("Ошибка"), tr("Не удалось добавить рецепт"));
        return;
    }
    m_model->refresh();
    refreshChart();
    refreshCategories();
    refreshRecipeCards();
    QMessageBox::information(this, tr("Рецепт создан"),
                             tr("Рецепт «%1» успешно создан.").arg(dialog.title()));
}

void MainWindow::editRecipeById(int id)
{
    QSqlQuery query;
    query.prepare("SELECT title,ingredients,steps,category,photo_path FROM recipes WHERE id=?");
    query.addBindValue(id);
    if (!query.exec() || !query.next()) return;
    RecipeDialog dialog(this);
    dialog.setValues(query.value(0).toString(), query.value(1).toString(),
                     query.value(2).toString(), query.value(3).toString(),
                     query.value(4).toString());
    if (dialog.exec() != QDialog::Accepted) return;
    m_database->updateRecipe(id, dialog.title(), dialog.ingredients(), dialog.steps(),
                             dialog.category(), dialog.photo());
    m_model->refresh();
    refreshChart();
    refreshCategories();
    refreshRecipeCards();
}

void MainWindow::removeRecipeById(int id)
{
    if (QMessageBox::question(this, tr("Удаление"), tr("Удалить этот рецепт?"))
        != QMessageBox::Yes) return;
    m_database->removeRecipe(id);
    m_model->refresh();
    refreshChart();
    refreshCategories();
    refreshRecipeCards();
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
    refreshRecipeCards();
}

void MainWindow::refreshRecipeCards()
{
    while (m_recipeCardsLayout->count() > 0) {
        QLayoutItem *item = m_recipeCardsLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    for (int row = 0; row < m_model->rowCount(); ++row) {
        const int id = m_model->data(m_model->index(row, 0)).toInt();
        const QString title = m_model->data(m_model->index(row, 1)).toString();
        const QString ingredients = m_model->data(m_model->index(row, 2)).toString();
        const QString photoPath = m_model->data(m_model->index(row, 5)).toString();

        auto *card = new QFrame(m_recipeCardsContainer);
        card->setObjectName("recipeCard");
        card->setAutoFillBackground(true);
        QPalette cardPalette = card->palette();
        cardPalette.setColor(QPalette::Window, Qt::white);
        card->setPalette(cardPalette);
        card->setStyleSheet(
            "background-color:#ffffff; border:none;");
        card->setFixedHeight(300);
        card->setMaximumWidth(920);
        card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        auto *cardLayout = new QHBoxLayout(card);
        cardLayout->setContentsMargins(14, 14, 14, 14);
        cardLayout->setSpacing(20);
        cardLayout->setStretch(0, 0);
        cardLayout->setStretch(1, 1);

        auto *photo = new QLabel(card);
        photo->setFixedSize(230, 220);
        photo->setAlignment(Qt::AlignCenter);
        photo->setStyleSheet("background:#e8ede4; color:#71806d; border-radius:10px;");
        QString resolvedPhotoPath = photoPath;
        if (!resolvedPhotoPath.isEmpty() && !QFileInfo::exists(resolvedPhotoPath)) {
            const QString nativePath = QDir::fromNativeSeparators(resolvedPhotoPath);
            if (nativePath.size() > 2 && nativePath.at(1) == ':' && nativePath.at(0).isLetter()) {
#ifdef Q_OS_LINUX
                resolvedPhotoPath = "/mnt/" + nativePath.left(1).toLower() +
                                    nativePath.mid(2);
#else
                resolvedPhotoPath = nativePath;
#endif
            }
        }
        QPixmap pixmap(resolvedPhotoPath);
        if (!pixmap.isNull())
            photo->setPixmap(pixmap.scaled(photo->size(), Qt::KeepAspectRatioByExpanding,
                                           Qt::SmoothTransformation));
        else
            photo->setText(tr("Фото\nрецепта"));

        auto *textPanel = new QWidget(card);
        textPanel->setAutoFillBackground(true);
        QPalette textPalette = textPanel->palette();
        textPalette.setColor(QPalette::Window, Qt::white);
        textPanel->setPalette(textPalette);
        textPanel->setStyleSheet("background:#ffffff;");
        textPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        textPanel->setMinimumWidth(220);
        auto *textLayout = new QVBoxLayout(textPanel);
        textLayout->setContentsMargins(0, 2, 0, 2);
        textLayout->setSpacing(8);
        auto *titleLabel = new QLabel(title, textPanel);
        QFont titleFont = titleLabel->font();
        titleFont.setPointSize(16);
        titleFont.setBold(true);
        titleLabel->setFont(titleFont);
        titleLabel->setStyleSheet("color:#34483a;");
        auto *ingredientsLabel = new QLabel(tr("<b>Ингредиенты</b><br>%1").arg(
            ingredients.toHtmlEscaped().replace("\n", "<br>")), textPanel);
        ingredientsLabel->setWordWrap(true);
        ingredientsLabel->setStyleSheet("color:#596158;");
        auto *openButton = new QPushButton(tr("Рецепт"), textPanel);
        openButton->setObjectName("recipeOpen");
        openButton->setStyleSheet("background:#67a9d8; color:white; border:none; border-radius:8px; padding:9px 14px;");
        auto *editButton = new QPushButton(tr("Редактировать"), textPanel);
        editButton->setObjectName("recipeEdit");
        editButton->setStyleSheet("background:#e67e22; color:white; border:none; border-radius:8px; padding:9px 14px;");
        auto *deleteButton = new QPushButton(tr("Удалить"), textPanel);
        deleteButton->setObjectName("recipeDelete");
        deleteButton->setStyleSheet("background:#d9534f; color:white; border:none; border-radius:8px; padding:9px 14px;");
        auto *actions = new QWidget(textPanel);
        auto *actionsLayout = new QHBoxLayout(actions);
        actionsLayout->setContentsMargins(0, 0, 0, 0);
        actionsLayout->setSpacing(8);
        actionsLayout->addWidget(openButton);
        actionsLayout->addWidget(editButton);
        actionsLayout->addWidget(deleteButton);
        actionsLayout->addStretch();
        textLayout->addWidget(titleLabel);
        textLayout->addWidget(ingredientsLabel);
        textLayout->addStretch();
        textLayout->addWidget(actions);
        cardLayout->addWidget(photo);
        cardLayout->addWidget(textPanel, 1);
        m_recipeCardsLayout->addWidget(card, row / 2, row % 2);
        connect(openButton, &QPushButton::clicked, this, [this, id]() { openRecipeById(id); });
        connect(editButton, &QPushButton::clicked, this, [this, id]() { editRecipeById(id); });
        connect(deleteButton, &QPushButton::clicked, this, [this, id]() { removeRecipeById(id); });
    }
}

void MainWindow::openRecipeById(int id)
{
    QSqlQuery query;
    query.prepare("SELECT title,ingredients,steps,category FROM recipes WHERE id=?");
    query.addBindValue(id);
    if (!query.exec() || !query.next()) return;
    const QString title = query.value(0).toString();
    const QString ingredients = query.value(1).toString();
    const QString steps = query.value(2).toString();
    const QString category = query.value(3).toString();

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
        refreshRecipeCards();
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
        refreshRecipeCards();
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
    if (!m_chart) return;
    QMap<QString,int> counts;
    QSqlQuery query("SELECT COALESCE(NULLIF(category,''),'Без категории'), COUNT(*) FROM recipes GROUP BY category");
    while (query.next()) counts[query.value(0).toString()] = query.value(1).toInt();
    m_chart->setCategoryCounts(counts);
}
