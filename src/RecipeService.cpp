#include "RecipeService.h"
#include <QNetworkAccessManager>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

RecipeService::RecipeService(QObject *parent) : QObject(parent) {}

void RecipeService::fetchRandom()
{
    auto *manager = new QNetworkAccessManager(this);
    QNetworkRequest request(QUrl("https://www.themealdb.com/api/json/v1/1/random.php"));
    request.setHeader(QNetworkRequest::UserAgentHeader, "RecipeBook/1.0");
    auto *reply = manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit failed(reply->errorString());
            return;
        }
        const QJsonObject root = QJsonDocument::fromJson(reply->readAll()).object();
        const QJsonArray meals = root["meals"].toArray();
        if (meals.isEmpty()) { emit failed(tr("API не вернуло рецепт")); return; }
        const QJsonObject meal = meals.first().toObject();
        QStringList ingredients;
        for (int i = 1; i <= 20; ++i) {
            const QString ingredient = meal[QString("strIngredient%1").arg(i)].toString().trimmed();
            const QString measure = meal[QString("strMeasure%1").arg(i)].toString().trimmed();
            if (!ingredient.isEmpty()) ingredients << (ingredient + (measure.isEmpty() ? "" : " — " + measure));
        }
        emit recipeFetched(meal["strMeal"].toString(), ingredients.join("\n"));
    });
}
