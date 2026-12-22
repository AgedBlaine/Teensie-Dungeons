#pragma once
#include "sound_engine.hpp"
namespace fx {
constexpr auto torch = "Light torch", door = "Stone door", overture = "Dungeon overture", pageTurn = "Turn page";
const VS transitionSounds = {torch, door, overture, pageTurn};
constexpr auto lockDie = "Lock die";
constexpr auto trayContact = "Die on tray";
constexpr auto diceContact = "Die on die";
constexpr auto liftGold="Lift gold",dropGold="Drop gold",openChest="Open chest",lootPop="Loot pop",campfire="Campfire";
const VS inventorySounds={liftGold,dropGold,openChest,lootPop,campfire};
const VS events = {"Hero dice",   "Enemy dice", "Path dice", "Click",    "Pick up die", "Slot die",
                   "Move item",   "Hit",        "Heal",      "Victory",  "Defeat",      "Camp",
                   "Merchant",    "Buy",        "Sell",      "Use item", "Unlock",      "Break bank",
                   "Rotate item", "Slash",      "Pierce",    "Bludgeon", "Armor block", "Armor break",
                   trayContact, diceContact, lockDie, torch, door, overture, pageTurn,liftGold,dropGold,openChest,lootPop,campfire};
const map<string, string> tactile = {{"Pick up die", "Die lift "},
                                     {"Slot die", "Die seat "},
                                     {"Move item", "Pack slide "},
                                     {"Rotate item", "Pack turn "}};

void defaultsForGame() {
    for (string family : {"Tap", "Clack", "Chime"})
        for (int j = 0; j < 3; j++) {
            float hz = (family == "Tap" ? 550 : family == "Clack" ? 330 : 730) * (1 + .09f * j);
            float len = family == "Tap" ? .065f : family == "Clack" ? .115f : .22f;
            PCM sample(int(rate * len));
            mt19937 noise(172 + j);
            for (int i = 0; i < sample.size(); i++) {
                float t = float(i) / rate, p = t / len;
                float v = sin(2 * PI * t * hz * (1 - .12f * p)) + .45f * sin(4.21f * PI * t * hz);
                if (family == "Clack")
                    v += (int(noise() % 2000) - 1000) * .002f * expf(-10 * p);
                sample[i] = v * .128f * expf(-5 * p);
            }
            clips.try_emplace(family + " " + str(j + 1),move(sample));
        }
    for (auto &[name, raw] : clips)
        live.edits[name] = {};
    for (int i = 0; i < events.size(); ++i) {
        auto &event = events[i];
        string family = i < 3 ? "Wood roll "
                        : has(VS{"Heal", "Victory", "Buy", "Sell", "Use item", "Camp", "Unlock"}, event)
                            ? "Chime "
                        : i == 3 || i == 4 || event == "Merchant" ? "Tap "
                                                                  : "Clack ";
        if (tactile.count(event))
            family = tactile.at(event);
        if (has(inventorySounds,event) || has(combatPools, event) || event == trayContact || event == diceContact || event == lockDie || has(transitionSounds,event))
            family = "TD " + event + " ";
        for (auto &[name, raw] : clips)
            if (name.starts_with(family)) {
                auto &layers = live.pools[event];
                if (layers.empty())
                    layers.emplace_back();
                layers.front().pool.push_back(name);
            }
    }
}
void applySettings(const fs::path &file, fs::path shared = {}) {
    auto loaded = J::parse(ifstream(file)).get<Library>();
    for (auto &[name, e] : loaded.edits)
        validate(e);
    if (!shared.empty()) {
        set<string> required;
        for (const auto &[event, layers] : loaded.pools)
            for (const auto &layer : layers)
                required.insert(layer.pool.begin(), layer.pool.end());
        loadFolder(shared, &required);
    }
    auto nextBank = live;
    for (auto &[name, e] : loaded.edits)
        if (clips.count(name))
            nextBank.edits[name] = e;
    for (auto &[id, layers] : loaded.pools) {
        for (auto &layer : layers)
            for (auto &name : layer.pool)
                if (!clips.count(name) || !loaded.edits.count(name))
                    throw runtime_error("Missing sample: " + name);
        nextBank.pools[id] = layers;
    }
    live = move(nextBank);
    last.clear();
}
} // namespace fx
