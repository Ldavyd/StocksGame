#ifndef NEWSGENERATOR_H
#define NEWSGENERATOR_H

#include <string>
#include <vector>
#include <map>
#include <random>
#include <algorithm>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QDebug>

using namespace std;

struct NewsTemplate {
    string symbol;
    string text;
    double impact;
};

struct ActiveSentiment {
    double bias = 0.0;
    int remainingTicks = 0;
};

class NewsGenerator {
private:
    vector<NewsTemplate> templates;
    map<string, ActiveSentiment> sentiments;
    vector<QJsonObject> recentNews;
public:
    NewsGenerator() {
        loadTemplate();
    }

    void loadTemplate() {
        templates.clear();

        QString filePath = QCoreApplication::applicationDirPath() + "/news_template.json";
        QFile file(filePath);

        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QJsonDocument json = QJsonDocument::fromJson(file.readAll());
            file.close();

            if (json.isArray()) {
                const QJsonArray array = json.array();
                for (const QJsonValue& val : array){
                    if (!val.isObject())
                        return;

                    QJsonObject obj = val.toObject();
                    NewsTemplate newsTemplate;
                    newsTemplate.symbol = obj["symbol"].toString("SINGLE").toUpper().toStdString();
                    newsTemplate.text = obj["text"].toString().toStdString();
                    newsTemplate.impact = obj["impact"].toDouble(0.0);

                    if (!newsTemplate.text.empty() && !newsTemplate.symbol.empty() && newsTemplate.impact != 0.0) {
                        templates.push_back(newsTemplate);
                    }
                }
                qDebug() << "[NEWS] Loaded" << templates.size() << "templates from" << filePath;
            }
        }else {
            qDebug() << "[NEWS WARNING] Could not open" << filePath << "- using fallback template.";
        }

        if (templates.empty()) {
            templates.push_back({"SINGLE", "Heavy trading volume surges in {SYMBOL}!", 0.08});
            templates.push_back({"ALL", "Market volatility spikes across all sectors!", -0.07});
        }
    }

    QJsonObject triggerRandomNews(const vector<string>& activeSymbols) {
        if (activeSymbols.empty() || templates.empty())
            return QJsonObject();

        static default_random_engine engine(time(nullptr));
        uniform_int_distribution<size_t> templateDist(0, templates.size() - 1);
        const NewsTemplate& newsTemplate = templates[templateDist(engine)];


        string targetSymbol = "ALL";
        QString formattedNewsText = QString::fromStdString(newsTemplate.text);

        if (newsTemplate.symbol == "SINGLE") {
            uniform_int_distribution<size_t> symbolDist(0, activeSymbols.size() - 1);
            targetSymbol = activeSymbols[symbolDist(engine)];

            formattedNewsText.replace("{SYMBOL}", QString::fromStdString(targetSymbol));
            sentiments[targetSymbol].bias += newsTemplate.impact;
            sentiments[targetSymbol].remainingTicks = 40;
        } else if (newsTemplate.symbol == "ALL") {
            formattedNewsText.replace("{SYMBOL}", "the broader market");
            for (const auto& symbol : activeSymbols) {
                sentiments[symbol].bias += newsTemplate.impact;
                sentiments[symbol].remainingTicks = 40;
            }
        }

        QJsonObject newsJson;
        newsJson["type"] = "MARKET_NEWS";
        newsJson["symbol"] = QString::fromStdString(targetSymbol);
        newsJson["text"] = formattedNewsText;
        newsJson["sentiment"] = (newsTemplate.impact >= 0.0) ? "Positive" : "Negative";

        int percentage = static_cast<int>(newsTemplate.impact * 100.0);
        newsJson["impactText"] = (percentage >= 0 ? "+" : "") + QString::number(percentage) + "%";
        newsJson["time"] = QDateTime::currentDateTime().toString("HH:mm:ss");

        recentNews.push_back(newsJson);
        if (recentNews.size() > 5) {
            recentNews.erase(recentNews.begin());
        }

        return newsJson;
    }

    double getBias(const string& symbol) const {
        auto it = sentiments.find(symbol);
        if (it == sentiments.end() || it->second.remainingTicks <= 0) {
            return 0.0;
        }
        return max(-0.20, min(0.20, it->second.bias));
    }

    void decaySentiments() {
        for (auto& [symbol, state] : sentiments) {
            if (state.remainingTicks > 0) {
                state.remainingTicks--;
                state.bias *= 0.95;
                if (state.remainingTicks == 0) {
                    state.bias = 0.0;
                }
            }
        }
    }

    const vector<QJsonObject>& getRecentNews() const {
        return recentNews;
    }
};

#endif // NEWSGENERATOR_H
