#pragma once
#include <QWidget>
class RecipeChart : public QWidget
{
    Q_OBJECT
public:
    explicit RecipeChart(QWidget *parent = nullptr);
    void setCategoryCounts(const QMap<QString,int> &counts);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    QMap<QString,int> m_counts;
};
