#pragma once
#include <QMainWindow>
class QTableView;
class QLineEdit;
class RecipeModel;
class DatabaseManager;
class RecipeChart;
class QCloseEvent;
class QTabWidget;
class QComboBox;
class QTableView;
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private slots:
    void addRecipe();
    void editRecipe();
    void removeRecipe();
    void filterRecipes();
    void exportData();
    void importData();
    void fetchApiRecipe();
    void refreshChart();
    void openRecipe();
    void refreshCategories();
private:
    void closeEvent(QCloseEvent *event) override;
    void setupUi();
    void setupActions();
    void loadSettings();
    void saveSettings();
    RecipeModel *m_model;
    DatabaseManager *m_database;
    RecipeChart *m_chart;
    QTableView *m_table;
    QTableView *m_managementTable;
    QLineEdit *m_search;
    QComboBox *m_categoryFilter;
    QTabWidget *m_tabs;
};
