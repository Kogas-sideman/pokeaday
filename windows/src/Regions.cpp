#include "Regions.h"

#include <QHash>

// Which games happened in which region, in the order they're shown
static const QVector<QPair<QString, QStringList>>& regions() {
    static const QVector<QPair<QString, QStringList>> all = {
        {"Kanto", {"red", "blue", "yellow", "firered", "leafgreen", "lets-go-pikachu", "lets-go-eevee"}},
        {"Johto", {"gold", "silver", "crystal", "heartgold", "soulsilver"}},
        {"Hoenn", {"ruby", "sapphire", "emerald", "omega-ruby", "alpha-sapphire"}},
        {"Sinnoh", {"diamond", "pearl", "platinum", "brilliant-diamond", "shining-pearl"}},
        {"Hisui", {"legends-arceus"}},
        {"Unova", {"black", "white", "black-2", "white-2"}},
        {"Kalos", {"x", "y", "legends-za"}},
        {"Alola", {"sun", "moon", "ultra-sun", "ultra-moon"}},
        {"Galar", {"sword", "shield"}},
        {"Paldea", {"scarlet", "violet"}},
    };
    return all;
}

QStringList regionNames() {
    QStringList names;
    for (const auto& region : regions()) names << region.first;
    return names;
}

QStringList gamesIn(const QString& region) {
    for (const auto& r : regions())
        if (r.first == region) return r.second;
    return {};
}

QVector<DexEntry> entriesFor(const QVector<DexEntry>& all, const QString& region, bool* fellBack) {
    if (fellBack) *fellBack = false;
    const QStringList games = gamesIn(region);
    if (games.isEmpty()) return all;                    // "All", or a region we don't know

    QVector<DexEntry> found;
    for (const DexEntry& entry : all)
        for (const QString& game : entry.games)
            if (games.contains(game)) {
                found << entry;
                break;
            }
    if (!found.isEmpty()) return found;
    if (fellBack) *fellBack = true;
    return all;
}
