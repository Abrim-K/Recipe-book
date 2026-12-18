#pragma once
#include <QMainWindow>
class QLineEdit;
class RecipeModel;
class DatabaseManager;
class RecipeChart;
class QCloseEvent;
class QComboBox;
class QScrollArea;
class QWidget;
class QVBoxLayout;
class QGridLayout;
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
private slots:
    void addRecipe();
    void filterRecipes();
    void exportData();
    void importData();
    void fetchApiRecipe();
    void refreshChart();
    void refreshCategories();
    void refreshRecipeCards();
    void openRecipeById(int id);
    void editRecipeById(int id);
    void removeRecipeById(int id);
private:
    void closeEvent(QCloseEvent *event) override;
    void setupUi();
    void setupActions();
    void loadSettings();
    void saveSettings();
    RecipeModel *m_model;
    DatabaseManager *m_database;
    RecipeChart *m_chart;
    QLineEdit *m_search;
    QComboBox *m_categoryFilter;
    QScrollArea *m_recipeCards;
    QWidget *m_recipeCardsContainer;
    QGridLayout *m_recipeCardsLayout;
};
