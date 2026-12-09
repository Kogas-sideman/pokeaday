// DexData.h - everything we know about the Pokemon, read from the file built into the app.
//
// That file is resources/dex.json, made by tools/build_windows.py. It has the same data as the
// ESP32 Pokedex, so the text works with no internet. Only the pictures are downloaded.
#pragma once

#include <QDate>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

struct DexEntry {
    QString text;
    QStringList games;              // every game with this exact text, like "red"
};

struct Evolution {
    int id = 0;
    int from = 0;                   // the id it evolves from, or 0 for the first stage
    QString name;
    QString how;                    // "Lv. 16", "Trade"...
};

// What can be different between forms, like Charizard and Mega Charizard X
struct Form {
    int key = 0;
    QString label;                  // "Mega X"
    QStringList types, abilities;
    double heightM = 0, weightKg = 0;       // weight 0 means nobody knows
    int stats[6] = {0, 0, 0, 0, 0, 0};      // HP, ATK, DEF, SPA, SPD, SPE
    QHash<QString, QString> pictures;       // style ("art", "art_s"...) -> where the picture is
};

// An appearance in the anime
struct Debut {
    QString form;                   // which form, or empty for the Pokemon itself
    QString where;                  // "Original series, episode 1"
    QString title;
};

struct Trainer {
    QString name, role;
};

struct Pokemon {
    int id = 0;
    QString name, genus;
    QString rank;                   // "Legendary", "Mythical" or empty
    QVector<DexEntry> entries;
    QVector<Evolution> evolutions;
    QVector<Form> forms;            // the first one is the normal one
    QVector<Debut> debuts;
    QVector<Trainer> trainers;
};

// Every Pokemon, in order. Number 1 is at position 0.
QVector<Pokemon> loadDex();

// The same Pokemon for everyone, all day. Same formula as the other Poke-A-Day versions.
int pokemonOfTheDay(const QDate& day);

// About 1 day in 20 is a shiny day
bool isShinyDay(const QDate& day);
