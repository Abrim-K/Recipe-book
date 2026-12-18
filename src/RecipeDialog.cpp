#include "RecipeDialog.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QHBoxLayout>

RecipeDialog::RecipeDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Рецепт"));
    m_title = new QLineEdit(this);
    m_ingredients = new QTextEdit(this);
    m_steps = new QTextEdit(this);
    m_category = new QLineEdit(this);
    m_photo = new QLineEdit(this);
    auto *choosePhoto = new QPushButton(tr("Выбрать фото"), this);
    auto *photoLayout = new QHBoxLayout;
    photoLayout->addWidget(m_photo);
    photoLayout->addWidget(choosePhoto);
    auto *layout = new QFormLayout(this);
    layout->addRow(tr("Название:"), m_title);
    layout->addRow(tr("Ингредиенты:"), m_ingredients);
    layout->addRow(tr("Шаги:"), m_steps);
    layout->addRow(tr("Категория:"), m_category);
    layout->addRow(tr("Фото:"), photoLayout);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, [this]() {
        if (m_title->text().trimmed().isEmpty() ||
            m_ingredients->toPlainText().trimmed().isEmpty() ||
            m_steps->toPlainText().trimmed().isEmpty()) {
            m_title->setFocus();
            return;
        }
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(choosePhoto, &QPushButton::clicked, this, [this]() {
        const QString file = QFileDialog::getOpenFileName(this, tr("Фото рецепта"), {},
                                                          tr("Изображения (*.png *.jpg *.jpeg)"));
        if (!file.isEmpty()) m_photo->setText(file);
    });
}

void RecipeDialog::setValues(const QString &title, const QString &ingredients,
                            const QString &steps, const QString &category,
                            const QString &photo)
{
    m_title->setText(title); m_ingredients->setPlainText(ingredients);
    m_steps->setPlainText(steps); m_category->setText(category); m_photo->setText(photo);
}
QString RecipeDialog::title() const { return m_title->text().trimmed(); }
QString RecipeDialog::ingredients() const { return m_ingredients->toPlainText().trimmed(); }
QString RecipeDialog::steps() const { return m_steps->toPlainText().trimmed(); }
QString RecipeDialog::category() const { return m_category->text().trimmed(); }
QString RecipeDialog::photo() const { return m_photo->text().trimmed(); }
