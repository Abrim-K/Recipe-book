#include "RecipeModel.h"
#include <QSqlRecord>
#include <QBrush>
#include <QColor>

RecipeModel::RecipeModel(QObject *parent) : QSqlQueryModel(parent)
{
    refresh();
}

void RecipeModel::refresh()
{
    setQuery("SELECT id, title, ingredients, steps, category, photo_path FROM recipes "
             "ORDER BY title COLLATE NOCASE");
    setHeaderData(0, Qt::Horizontal, tr("ID"));
    setHeaderData(1, Qt::Horizontal, tr("Название"));
    setHeaderData(2, Qt::Horizontal, tr("Ингредиенты"));
    setHeaderData(3, Qt::Horizontal, tr("Шаги"));
    setHeaderData(4, Qt::Horizontal, tr("Категория"));
    setHeaderData(5, Qt::Horizontal, tr("Фото"));
}

QVariant RecipeModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::TextAlignmentRole && index.column() == 0)
        return Qt::AlignCenter;
    if (role == Qt::ToolTipRole)
        return QSqlQueryModel::data(index, Qt::DisplayRole);
    return QSqlQueryModel::data(index, role);
}
