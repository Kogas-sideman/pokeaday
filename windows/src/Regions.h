// Regions.h - the region picker. Each region has its own games, and choosing a region
// shows only the Pokedex entries from those games.
#pragma once

#include <QStringList>
#include <QVector>

#include "DexData.h"

// Kanto, Johto, Hoenn, Sinnoh, Hisui, Unova, Kalos, Alola, Galar, Paldea
QStringList regionNames();

// The games set in that region, with the names dex.json uses, like "red" or "lets-go-pikachu"
QStringList gamesIn(const QString& region);

// The entries from that region's games. An empty region means all of them. If the Pokemon has no
// entries from there, you get all of them and "fellBack" is set to true.
QVector<DexEntry> entriesFor(const QVector<DexEntry>& all, const QString& region, bool* fellBack);
