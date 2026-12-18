#pragma once
#include <QSqlQueryModel>

class RecipeModel : public QSqlQueryModel
{
    Q_OBJECT
public:
    explicit RecipeModel(QObject *parent = nullptr);
    void refresh();
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
};
