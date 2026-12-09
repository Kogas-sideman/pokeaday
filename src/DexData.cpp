#include "DexData.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

// ===================== READING THE FILE =====================

static QStringList readTexts(const QJsonValue& value) {
    QStringList list;
    for (const QJsonValue& item : value.toArray()) list << item.toString();
    return list;
}

static Form readForm(const QJsonObject& o) {
    Form f;
    f.key = o["key"].toInt();
    f.label = o["label"].toString();
    f.types = readTexts(o["types"]);
    f.abilities = readTexts(o["abilities"]);
    f.heightM = o["height_m"].toDouble();
    f.weightKg = o["weight_kg"].toDouble();
    const QJsonArray stats = o["stats"].toArray();
    for (int i = 0; i < 6 && i < stats.size(); i++) f.stats[i] = stats[i].toInt();
    const QJsonObject pictures = o["pictures"].toObject();
    for (auto it = pictures.begin(); it != pictures.end(); ++it) f.pictures[it.key()] = it.value().toString();
    return f;
}

// Adds a dex entry. If an earlier entry has the same text, just adds the game to it.
static void addEntry(Pokemon& p, const QString& game, const QString& text) {
    for (DexEntry& e : p.entries) {
        if (e.text == text) {
            e.games << game;
            return;
        }
    }
    p.entries.append({text, {game}});
}

static Pokemon readPokemon(const QJsonObject& o) {
    Pokemon p;
    p.id = o["id"].toInt();
    p.name = o["name"].toString();
    p.genus = o["genus"].toString();
    p.rank = o["rank"].toString();
    for (const QJsonValue& v : o["entries"].toArray()) addEntry(p, v["game"].toString(), v["text"].toString());
    for (const QJsonValue& v : o["evolutions"].toArray())
        p.evolutions.append({v["id"].toInt(), v["from"].toInt(), v["name"].toString(), v["how"].toString()});
    for (const QJsonValue& v : o["debuts"].toArray())
        p.debuts.append({v["form"].toString(), v["where"].toString(), v["title"].toString()});
    for (const QJsonValue& v : o["trainers"].toArray()) p.trainers.append({v["name"].toString(), v["role"].toString()});
    for (const QJsonValue& v : o["forms"].toArray()) p.forms.append(readForm(v.toObject()));
    return p;
}

QVector<Pokemon> loadDex() {
    QVector<Pokemon> dex;
    QFile file(":/dex.json");                   // ":/" means it's inside the .exe
    if (!file.open(QIODevice::ReadOnly)) return dex;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    for (const QJsonValue& v : doc["pokemon"].toArray()) {
        Pokemon p = readPokemon(v.toObject());
        if (!p.forms.isEmpty()) dex.append(p);
    }
    return dex;
}

// ===================== TODAY =====================

int pokemonOfTheDay(const QDate& day) {
    int seed = day.year() * 10000 + day.month() * 100 + day.day();
    return (seed % 1025) + 1;
}

bool isShinyDay(const QDate& day) {
    QString text = day.toString("yyyyMMdd") + "_shiny_salt";
    QByteArray hash = QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Md5);
    return static_cast<unsigned char>(hash[0]) < 13;        // 13 chances out of 256
}
