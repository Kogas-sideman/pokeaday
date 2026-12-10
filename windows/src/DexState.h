// DexState.h - which Pokemon is on screen, and today's Pokemon. QML sees this as "Dex".
//
// Dex.pokemon holds everything about the one on screen, ready for the screens to show:
//   id, number ("#0006"), name, genus, rank, forms, evolutions, debuts, trainers
// Each form has key, label, types, abilities, heightM, weightKg (0 means unknown), stats (6 numbers)
// and pictures. Dex.entries are its Pokedex entries from the region picked in the settings.
#pragma once

#include <QColor>
#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include "DexData.h"

class AppSettings;
class Tracker;

class DexState : public QObject {
    Q_OBJECT
    Q_PROPERTY(int id READ id NOTIFY changed)
    Q_PROPERTY(int form READ form NOTIFY changed)
    Q_PROPERTY(QVariantMap pokemon READ pokemon NOTIFY changed)
    Q_PROPERTY(QVariantList entries READ entries NOTIFY changed)
    Q_PROPERTY(bool entriesFellBack READ entriesFellBack NOTIFY changed)
    Q_PROPERTY(int todayId READ todayId NOTIFY dayChanged)
    Q_PROPERTY(bool shinyDay READ shinyDay NOTIFY dayChanged)
    Q_PROPERTY(QDateTime nextDay READ nextDay NOTIFY dayChanged)

public:
    DexState(AppSettings& settings, Tracker& tracker, QObject* parent = nullptr);

    const QVector<Pokemon>& dex() const { return m_dex; }
    int id() const { return m_id; }
    int form() const { return m_form; }
    QVariantMap pokemon() const { return m_pokemon; }
    QVariantList entries() const { return m_entries; }
    bool entriesFellBack() const { return m_fellBack; }
    int todayId() const { return m_todayId; }
    bool shinyDay() const { return m_shinyDay; }
    QDateTime nextDay() const { return m_nextDay; }

    Q_INVOKABLE void goTo(int id);                  // 1 to 1025; anything else is ignored
    Q_INVOKABLE void next();                        // after 1025 comes 1
    Q_INVOKABLE void previous();
    Q_INVOKABLE void random();
    Q_INVOKABLE void today();                       // also marks today's Pokemon as seen
    Q_INVOKABLE void chooseForm(int index);

    // Moves on to the new day's Pokemon if the date has changed. Runs every half a minute,
    // so a computer that slept through midnight catches up soon after it wakes.
    Q_INVOKABLE void checkDay();
    void pretendDayForTests(const QDate& day) { m_today = day; }

    // The basics about any Pokemon, for the evolution cards: id, name, types, art, art_s, pixel
    Q_INVOKABLE QVariantMap brief(int id) const;

    // "lets-go-pikachu" -> "Let's Go Pikachu", and that game's color, light enough to read on black
    Q_INVOKABLE QString gameName(const QString& game) const;
    Q_INVOKABLE QColor gameColor(const QString& game) const;

signals:
    void changed();
    void dayChanged();

private:
    void startDay();                                // works out today's Pokemon and when the next day starts
    void refresh();                                 // rebuilds pokemon and entries, then says changed()
    void refreshEntries();

    AppSettings& m_settings;
    Tracker& m_tracker;
    QVector<Pokemon> m_dex;
    int m_id = 1;
    int m_form = 0;
    QVariantMap m_pokemon;
    QVariantList m_entries;
    bool m_fellBack = false;
    QDate m_today;
    int m_todayId = 1;
    bool m_shinyDay = false;
    QDateTime m_nextDay;
    QTimer m_midnight;
    QTimer m_dayCheck;
};
