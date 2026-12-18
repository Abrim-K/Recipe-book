#pragma once
#include <QDialog>
class QLineEdit;
class QTextEdit;
class RecipeDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RecipeDialog(QWidget *parent = nullptr);
    void setValues(const QString &title, const QString &ingredients,
                   const QString &steps, const QString &category,
                   const QString &photo);
    QString title() const;
    QString ingredients() const;
    QString steps() const;
    QString category() const;
    QString photo() const;
private:
    QLineEdit *m_title;
    QTextEdit *m_ingredients;
    QTextEdit *m_steps;
    QLineEdit *m_category;
    QLineEdit *m_photo;
};
