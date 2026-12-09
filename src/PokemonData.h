// PokemonData.h - the names and colors of games and types.
#pragma once

#include <QString>
#include <QStringList>
#include <QMap>
#include <QColor>
#include <QVector>

// ===================== CONSTANTS =====================

namespace GameData {

inline QMap<QString, QString> displayNames() {
    return {
        {"red","Red"},{"blue","Blue"},{"yellow","Yellow"},
        {"gold","Gold"},{"silver","Silver"},{"crystal","Crystal"},
        {"ruby","Ruby"},{"sapphire","Sapphire"},{"emerald","Emerald"},
        {"firered","FireRed"},{"leafgreen","LeafGreen"},
        {"diamond","Diamond"},{"pearl","Pearl"},{"platinum","Platinum"},
        {"heartgold","HeartGold"},{"soulsilver","SoulSilver"},
        {"black","Black"},{"white","White"},{"black-2","Black 2"},{"white-2","White 2"},
        {"x","X"},{"y","Y"},{"omega-ruby","Omega Ruby"},{"alpha-sapphire","Alpha Sapphire"},
        {"sun","Sun"},{"moon","Moon"},{"ultra-sun","Ultra Sun"},{"ultra-moon","Ultra Moon"},
        {"lets-go-pikachu","Let's Go Pikachu"},{"lets-go-eevee","Let's Go Eevee"},
        {"sword","Sword"},{"shield","Shield"},{"brilliant-diamond","Brilliant Diamond"},{"shining-pearl","Shining Pearl"},
        {"legends-arceus","Legends: Arceus"},
        {"scarlet","Scarlet"},{"violet","Violet"},{"legends-za","Legends: Z-A"},
    };
}

inline QMap<QString, QColor> gameColors() {
    return {
        {"red",QColor("#FF1111")},{"blue",QColor("#1111FF")},{"yellow",QColor("#FFD733")},
        {"gold",QColor("#DAA520")},{"silver",QColor("#C0C0C0")},{"crystal",QColor("#4FD5D6")},
        {"ruby",QColor("#A00000")},{"sapphire",QColor("#0000A0")},{"emerald",QColor("#00A000")},
        {"firered",QColor("#FF7327")},{"leafgreen",QColor("#00DD00")},
        {"diamond",QColor("#AAAAFF")},{"pearl",QColor("#FFAAAA")},{"platinum",QColor("#999999")},
        {"heartgold",QColor("#B69E00")},{"soulsilver",QColor("#C0C0C0")},
        {"black",QColor("#888888")},{"white",QColor("#E0E0E0")},
        {"black-2",QColor("#888888")},{"white-2",QColor("#E0E0E0")},
        {"x",QColor("#025DA6")},{"y",QColor("#EA1A3E")},
        {"omega-ruby",QColor("#CF3025")},{"alpha-sapphire",QColor("#26649C")},
        {"sun",QColor("#F1912B")},{"moon",QColor("#5599CA")},
        {"ultra-sun",QColor("#E95B2B")},{"ultra-moon",QColor("#2A6BBF")},
        {"lets-go-pikachu",QColor("#F5DA00")},{"lets-go-eevee",QColor("#C88B51")},
        {"sword",QColor("#00A1E9")},{"shield",QColor("#BF004F")},
        {"brilliant-diamond",QColor("#44BAE5")},{"shining-pearl",QColor("#DA7D99")},
        {"legends-arceus",QColor("#36597B")},
        {"scarlet",QColor("#F34024")},{"violet",QColor("#7B2D8B")},
        {"legends-za",QColor("#3FA66B")},
    };
}

inline QMap<QString, QColor> typeColors() {
    return {
        {"normal",QColor("#A8A77A")},{"fire",QColor("#EE8130")},{"water",QColor("#6390F0")},
        {"electric",QColor("#F7D02C")},{"grass",QColor("#7AC74C")},{"ice",QColor("#96D9D6")},
        {"fighting",QColor("#C22E28")},{"poison",QColor("#A33EA1")},{"ground",QColor("#E2BF65")},
        {"flying",QColor("#A98FF3")},{"psychic",QColor("#F95587")},{"bug",QColor("#A6B91A")},
        {"rock",QColor("#B6A136")},{"ghost",QColor("#735797")},{"dragon",QColor("#6F35FC")},
        {"dark",QColor("#705746")},{"steel",QColor("#B7B7CE")},{"fairy",QColor("#D685AD")},
    };
}

inline QVector<QPair<QString, QStringList>> gameGroups() {
    return {
        {"GEN 1", {"red","blue","yellow"}},
        {"GEN 2", {"gold","silver","crystal"}},
        {"GEN 3", {"ruby","sapphire","emerald","firered","leafgreen"}},
        {"GEN 4", {"diamond","pearl","platinum","heartgold","soulsilver"}},
        {"GEN 5", {"black","white","black-2","white-2"}},
        {"GEN 6", {"x","y","omega-ruby","alpha-sapphire"}},
        {"GEN 7", {"sun","moon","ultra-sun","ultra-moon","lets-go-pikachu","lets-go-eevee"}},
        {"GEN 8", {"sword","shield","brilliant-diamond","shining-pearl","legends-arceus"}},
        {"GEN 9", {"scarlet","violet","legends-za"}},
    };
}

inline QStringList allGames() {
    QStringList all;
    for (auto& [gen, games] : gameGroups()) all << games;
    return all;
}

} // namespace GameData
