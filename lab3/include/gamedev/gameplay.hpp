#pragma once
#include <algorithm>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "common.hpp"
#include "exceptions.hpp"

namespace gamedev {

// Описание: Базовый (абстрактный) предмет игрового мира
class Item {
protected:
    int id_;
    std::string name_;
    double price_;
    double weight_;

public:
    Item(int id, std::string name, double price, double weight)
        : id_(id), name_(std::move(name)), price_(price), weight_(weight) {
        if (id_ < 0 || name_.empty() || price_ < 0 || weight_ < 0) throw InvalidProjectDataException("Некорректный предмет");
    }
    virtual ~Item() = default;
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    double price() const { return price_; }
    double weight() const { return weight_; }
    virtual std::string type() const = 0;
    virtual double value() const { return price_; }
    void discount(double percent) {
        if (percent <= 0 || percent >= 100) throw InvalidProjectDataException("Недопустимая скидка");
        price_ -= price_ * percent / 100.0;
    }
};

// Описание: Оружие с прочностью
class Weapon : public Item {
    int damage_;
    int durability_;
    int maxDurability_;

public:
    Weapon(int id, std::string name, double price, double weight, int damage, int durability)
        : Item(id, std::move(name), price, weight), damage_(damage), durability_(durability), maxDurability_(durability) {
        if (damage_ <= 0 || durability_ <= 0) throw InvalidProjectDataException("Некорректное оружие");
    }
    std::string type() const override { return "Weapon"; }
    double value() const override { return price_ * durability_ / maxDurability_; }
    int damage() const { return damage_; }
    int durability() const { return durability_; }
    bool isBroken() const { return durability_ <= 0; }
    int attackPower() const {
        if (isBroken()) throw InvalidPlayerActionException("Оружие сломано");
        return damage_;
    }
    void wear(int amount = 1) { durability_ = std::max(0, durability_ - amount); }
    void repair() { durability_ = maxDurability_; }
    void enchant(int bonus) {
        if (bonus <= 0) throw InvalidProjectDataException("Бонус должен быть положительным");
        damage_ += bonus;
    }
};

// Описание: Броня, поглощающая часть урона
class Armor : public Item {
    int defense_;
    int durability_;

public:
    Armor(int id, std::string name, double price, double weight, int defense, int durability)
        : Item(id, std::move(name), price, weight), defense_(defense), durability_(durability) {
        if (defense_ < 0 || durability_ <= 0) throw InvalidProjectDataException("Некорректная броня");
    }
    std::string type() const override { return "Armor"; }
    int defense() const { return defense_; }
    int durability() const { return durability_; }
    bool isBroken() const { return durability_ <= 0; }
    int absorb(int damage) {
        if (isBroken()) return damage;
        --durability_;
        return std::max(0, damage - defense_);
    }
    void repair(int amount) {
        if (amount <= 0) throw InvalidProjectDataException("Некорректный ремонт");
        durability_ += amount;
    }
};

// Описание: Зелье лечения с ограниченным числом доз
class Potion : public Item {
    int healAmount_;
    int doses_;

public:
    Potion(int id, std::string name, double price, int healAmount, int doses)
        : Item(id, std::move(name), price, 0.2), healAmount_(healAmount), doses_(doses) {
        if (healAmount_ <= 0 || doses_ <= 0) throw InvalidProjectDataException("Некорректное зелье");
    }
    std::string type() const override { return "Potion"; }
    int healAmount() const { return healAmount_; }
    int doses() const { return doses_; }
    bool isEmpty() const { return doses_ == 0; }
    int drink() {
        if (doses_ == 0) throw InvalidPlayerActionException("Зелье закончилось");
        --doses_;
        return healAmount_;
    }
    void refill(int d) {
        if (d <= 0) throw InvalidProjectDataException("Некорректное число доз");
        doses_ += d;
    }
};

// Описание: Инвентарь игрока с лимитом по слотам и весу
class Inventory {
    int slots_;
    double maxWeight_;
    std::vector<std::shared_ptr<Item>> items_;

public:
    Inventory(int slots = 20, double maxWeight = 50.0) : slots_(slots), maxWeight_(maxWeight) {
        if (slots_ <= 0 || maxWeight_ <= 0) throw InvalidProjectDataException("Некорректный инвентарь");
    }
    int count() const { return static_cast<int>(items_.size()); }
    bool isFull() const { return count() >= slots_; }
    double totalWeight() const {
        double w = 0;
        for (const auto& i : items_) w += i->weight();
        return w;
    }
    double totalValue() const {
        double v = 0;
        for (const auto& i : items_) v += i->value();
        return v;
    }
    void add(std::shared_ptr<Item> item) {
        if (!item) throw InvalidProjectDataException("Пустой предмет");
        if (isFull()) throw InventoryFullException("Нет свободных слотов");
        if (totalWeight() + item->weight() > maxWeight_) throw InventoryFullException("Превышен лимит веса");
        items_.push_back(std::move(item));
    }
    std::shared_ptr<Item> find(int id) const {
        for (const auto& i : items_)
            if (i->id() == id) return i;
        throw InvalidPlayerActionException("Предмет не найден в инвентаре");
    }
    std::shared_ptr<Item> take(int id) {
        auto it = std::find_if(items_.begin(), items_.end(), [id](const std::shared_ptr<Item>& i) { return i->id() == id; });
        if (it == items_.end()) throw InvalidPlayerActionException("Предмет не найден в инвентаре");
        auto item = *it;
        items_.erase(it);
        return item;
    }
    int countByType(const std::string& type) const {
        return static_cast<int>(std::count_if(items_.begin(), items_.end(),
                                              [&type](const std::shared_ptr<Item>& i) { return i->type() == type; }));
    }
    void sortByValue() {
        std::sort(items_.begin(), items_.end(),
                  [](const std::shared_ptr<Item>& a, const std::shared_ptr<Item>& b) { return a->value() > b->value(); });
    }
};

// Описание: Характеристики персонажа: здоровье, мана, опыт и уровень
class PlayerStats {
    int health_;
    int maxHealth_;
    int mana_;
    int strength_;
    int level_;
    int xp_;

public:
    PlayerStats(int maxHealth = 100, int mana = 50, int strength = 5)
        : health_(maxHealth), maxHealth_(maxHealth), mana_(mana), strength_(strength), level_(1), xp_(0) {
        if (maxHealth_ <= 0 || mana_ < 0 || strength_ < 0) throw InvalidProjectDataException("Некорректные характеристики");
    }
    int health() const { return health_; }
    int maxHealth() const { return maxHealth_; }
    int mana() const { return mana_; }
    int strength() const { return strength_; }
    int level() const { return level_; }
    int xp() const { return xp_; }
    bool isAlive() const { return health_ > 0; }
    int xpToNextLevel() const { return level_ * 100; }
    bool gainXp(int amount) {
        if (amount < 0) throw InvalidProjectDataException("Отрицательный опыт");
        xp_ += amount;
        bool leveled = false;
        while (xp_ >= xpToNextLevel()) {
            xp_ -= xpToNextLevel();
            ++level_;
            maxHealth_ += 10;
            strength_ += 1;
            health_ = maxHealth_;
            leveled = true;
        }
        return leveled;
    }
    void takeDamage(int d) {
        if (d < 0) throw InvalidProjectDataException("Отрицательный урон");
        health_ = std::max(0, health_ - d);
    }
    void heal(int h) {
        if (h < 0) throw InvalidProjectDataException("Отрицательное лечение");
        health_ = std::min(maxHealth_, health_ + h);
    }
    void spendMana(int m) {
        if (m > mana_) throw InsufficientResourcesException("Недостаточно маны");
        mana_ -= m;
    }
    void restoreMana(int m) { mana_ += m; }
    double healthRatio() const { return static_cast<double>(health_) / maxHealth_; }
};

// Описание: Активное умение с затратой маны и перезарядкой
class Skill {
    std::string name_;
    int manaCost_;
    int power_;
    int cooldown_;
    int remaining_;

public:
    Skill(std::string name, int manaCost, int power, int cooldown)
        : name_(std::move(name)), manaCost_(manaCost), power_(power), cooldown_(cooldown), remaining_(0) {
        if (name_.empty() || manaCost_ < 0 || power_ <= 0 || cooldown_ < 0) throw InvalidProjectDataException("Некорректное умение");
    }
    const std::string& name() const { return name_; }
    int manaCost() const { return manaCost_; }
    int power() const { return power_; }
    bool isReady() const { return remaining_ == 0; }
    int use() {
        if (!isReady()) throw InvalidPlayerActionException("Умение перезаряжается");
        remaining_ = cooldown_;
        return power_;
    }
    void tick() {
        if (remaining_ > 0) --remaining_;
    }
    void upgrade() { power_ += power_ / 5 + 1; }
};

class Enemy;

// Описание: Игрок — управляемый персонаж
class Player {
    int id_;
    std::string name_;
    PlayerStats stats_;
    Inventory inventory_;
    std::shared_ptr<Weapon> weapon_;
    std::shared_ptr<Armor> armor_;
    std::vector<Skill> skills_;
    Vec2 position_;
    int gold_;

public:
    Player(int id, std::string name, int gold = 0)
        : id_(id), name_(std::move(name)), position_(0, 0), gold_(gold) {
        if (id_ < 0 || name_.empty() || gold_ < 0) throw InvalidProjectDataException("Некорректный игрок");
    }
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    PlayerStats& stats() { return stats_; }
    const PlayerStats& stats() const { return stats_; }
    Inventory& inventory() { return inventory_; }
    const Vec2& position() const { return position_; }
    int gold() const { return gold_; }
    bool isDead() const { return !stats_.isAlive(); }
    void requireAlive() const {
        if (isDead()) throw PlayerDeadException("Игрок " + name_ + " погиб");
    }
    void equipWeapon(std::shared_ptr<Weapon> w) {
        requireAlive();
        if (!w) throw InvalidProjectDataException("Пустое оружие");
        weapon_ = std::move(w);
    }
    void equipArmor(std::shared_ptr<Armor> a) {
        requireAlive();
        if (!a) throw InvalidProjectDataException("Пустая броня");
        armor_ = std::move(a);
    }
    bool hasWeapon() const { return weapon_ != nullptr; }
    void move(const Vec2& delta) {
        requireAlive();
        position_ = position_.plus(delta);
    }
    void earnGold(int amount) {
        if (amount < 0) throw InvalidProjectDataException("Отрицательная сумма");
        gold_ += amount;
    }
    void spendGold(int amount) {
        if (amount < 0) throw InvalidProjectDataException("Отрицательная сумма");
        if (amount > gold_) throw InsufficientResourcesException("Недостаточно золота");
        gold_ -= amount;
    }
    void learnSkill(const Skill& s) {
        for (const auto& k : skills_)
            if (k.name() == s.name()) throw InvalidPlayerActionException("Умение уже изучено");
        skills_.push_back(s);
    }
    int skillCount() const { return static_cast<int>(skills_.size()); }
    int castSkill(const std::string& name) {
        requireAlive();
        for (auto& k : skills_)
            if (k.name() == name) {
                stats_.spendMana(k.manaCost());
                return k.use() + stats_.strength();
            }
        throw InvalidPlayerActionException("Умение не изучено");
    }
    void endTurn() {
        for (auto& k : skills_) k.tick();
    }
    int attackPower() const {
        int p = stats_.strength();
        if (weapon_) p += weapon_->attackPower();
        return p;
    }
    int takeHit(int damage) {
        requireAlive();
        int real = armor_ ? armor_->absorb(damage) : damage;
        stats_.takeDamage(real);
        return real;
    }
    void drinkPotion(int potionId) {
        requireAlive();
        auto item = inventory_.find(potionId);
        auto potion = std::dynamic_pointer_cast<Potion>(item);
        if (!potion) throw InvalidPlayerActionException("Это не зелье");
        stats_.heal(potion->drink());
        if (potion->isEmpty()) inventory_.take(potionId);
    }
    int attack(Enemy& enemy);
    void respawn() { stats_.heal(stats_.maxHealth()); position_ = Vec2(0, 0); }
};

// Описание: Противник с простым ИИ
class Enemy {
protected:
    std::string name_;
    int health_;
    int damage_;
    int rewardXp_;
    Vec2 position_;

public:
    Enemy(std::string name, int health, int damage, int rewardXp, Vec2 position = Vec2())
        : name_(std::move(name)), health_(health), damage_(damage), rewardXp_(rewardXp), position_(position) {
        if (name_.empty() || health_ <= 0 || damage_ < 0 || rewardXp_ < 0) throw InvalidProjectDataException("Некорректный враг");
    }
    virtual ~Enemy() = default;
    const std::string& name() const { return name_; }
    int health() const { return health_; }
    int damage() const { return damage_; }
    int rewardXp() const { return rewardXp_; }
    const Vec2& position() const { return position_; }
    bool isDead() const { return health_ <= 0; }
    virtual int attackDamage() const { return damage_; }
    virtual void takeDamage(int d) {
        if (d < 0) throw InvalidProjectDataException("Отрицательный урон");
        health_ = std::max(0, health_ - d);
    }
    bool canSee(const Player& p, double radius) const { return position_.distanceTo(p.position()) <= radius; }
    void moveTowards(const Vec2& target, double step) {
        double d = position_.distanceTo(target);
        if (d < 1e-9) return;
        double k = std::min(1.0, step / d);
        position_ = Vec2(position_.x() + (target.x() - position_.x()) * k, position_.y() + (target.y() - position_.y()) * k);
    }
    int attackPlayer(Player& p) { return p.takeHit(attackDamage()); }
};

inline int Player::attack(Enemy& enemy) {
    requireAlive();
    if (enemy.isDead()) throw InvalidPlayerActionException("Враг уже побеждён");
    int dmg = attackPower();
    if (weapon_) weapon_->wear();
    enemy.takeDamage(dmg);
    if (enemy.isDead()) {
        stats_.gainXp(enemy.rewardXp());
        gold_ += enemy.rewardXp() / 2;
    }
    return dmg;
}

// Описание: Босс: многофазный противник, наращивающий урон
class Boss : public Enemy {
    int phase_;
    int maxHealth_;
    bool enraged_;

public:
    Boss(std::string name, int health, int damage, int rewardXp, Vec2 position = Vec2())
        : Enemy(std::move(name), health, damage, rewardXp, position), phase_(1), maxHealth_(health), enraged_(false) {}
    int phase() const { return phase_; }
    bool isEnraged() const { return enraged_; }
    int attackDamage() const override { return damage_ * phase_ * (enraged_ ? 2 : 1); }
    void takeDamage(int d) override {
        Enemy::takeDamage(d);
        double ratio = static_cast<double>(health_) / maxHealth_;
        if (ratio < 0.66 && phase_ < 2) phase_ = 2;
        if (ratio < 0.33 && phase_ < 3) phase_ = 3;
        if (ratio < 0.15) enraged_ = true;
    }
    void heal(int h) { health_ = std::min(maxHealth_, health_ + h); }
};

// Описание: Реплики диалога с NPC
class Dialogue {
    std::vector<std::string> lines_;
    size_t index_;

public:
    Dialogue() : index_(0) {}
    void addLine(const std::string& line) {
        if (line.empty()) throw InvalidProjectDataException("Пустая реплика");
        lines_.push_back(line);
    }
    bool hasMore() const { return index_ < lines_.size(); }
    const std::string& next() {
        if (!hasMore()) throw InvalidPlayerActionException("Диалог закончен");
        return lines_[index_++];
    }
    void reset() { index_ = 0; }
    int size() const { return static_cast<int>(lines_.size()); }
};

enum class QuestState { NotStarted, Active, Completed, Failed };

// Описание: Квест с целью-счётчиком и наградой
class Quest {
    int id_;
    std::string title_;
    int goal_;
    int progress_;
    int rewardXp_;
    int rewardGold_;
    QuestState state_;

public:
    Quest(int id, std::string title, int goal, int rewardXp, int rewardGold)
        : id_(id), title_(std::move(title)), goal_(goal), progress_(0), rewardXp_(rewardXp), rewardGold_(rewardGold),
          state_(QuestState::NotStarted) {
        if (id_ < 0 || title_.empty() || goal_ <= 0 || rewardXp_ < 0 || rewardGold_ < 0)
            throw InvalidProjectDataException("Некорректный квест");
    }
    int id() const { return id_; }
    const std::string& title() const { return title_; }
    QuestState state() const { return state_; }
    int progress() const { return progress_; }
    int goal() const { return goal_; }
    void start() {
        if (state_ != QuestState::NotStarted) throw QuestStateException("Квест уже начат");
        state_ = QuestState::Active;
    }
    void advance(int n = 1) {
        if (state_ != QuestState::Active) throw QuestStateException("Квест не активен");
        progress_ = std::min(goal_, progress_ + n);
        if (progress_ == goal_) state_ = QuestState::Completed;
    }
    void fail() {
        if (state_ != QuestState::Active) throw QuestStateException("Квест не активен");
        state_ = QuestState::Failed;
    }
    void claimReward(Player& p) {
        if (state_ != QuestState::Completed) throw QuestStateException("Квест не завершён");
        p.stats().gainXp(rewardXp_);
        p.earnGold(rewardGold_);
    }
    double percent() const { return 100.0 * progress_ / goal_; }
};

// Описание: Неигровой персонаж, выдающий квесты
class NPC {
    std::string name_;
    Dialogue dialogue_;
    std::shared_ptr<Quest> quest_;
    Vec2 position_;

public:
    NPC(std::string name, Vec2 position = Vec2()) : name_(std::move(name)), position_(position) {
        if (name_.empty()) throw InvalidProjectDataException("Пустое имя NPC");
    }
    const std::string& name() const { return name_; }
    Dialogue& dialogue() { return dialogue_; }
    void giveQuest(std::shared_ptr<Quest> q) {
        if (!q) throw InvalidProjectDataException("Пустой квест");
        quest_ = std::move(q);
    }
    bool hasQuest() const { return quest_ != nullptr; }
    std::shared_ptr<Quest> offerQuest() {
        if (!quest_) throw QuestStateException("У NPC нет квеста");
        if (quest_->state() == QuestState::NotStarted) quest_->start();
        return quest_;
    }
    bool isNear(const Player& p, double r) const { return position_.distanceTo(p.position()) <= r; }
};

// Описание: Игровой уровень с врагами и границами
class Level {
    int number_;
    double width_;
    double height_;
    std::vector<std::shared_ptr<Enemy>> enemies_;
    Vec2 spawn_;

public:
    Level(int number, double width, double height, Vec2 spawn = Vec2())
        : number_(number), width_(width), height_(height), spawn_(spawn) {
        if (number_ <= 0 || width_ <= 0 || height_ <= 0) throw InvalidLevelException("Некорректный уровень");
    }
    int number() const { return number_; }
    const Vec2& spawn() const { return spawn_; }
    bool isInside(const Vec2& p) const { return p.x() >= 0 && p.y() >= 0 && p.x() <= width_ && p.y() <= height_; }
    void addEnemy(std::shared_ptr<Enemy> e) {
        if (!e) throw InvalidProjectDataException("Пустой враг");
        if (!isInside(e->position())) throw InvalidLevelException("Враг вне границ уровня");
        enemies_.push_back(std::move(e));
    }
    int enemyCount() const { return static_cast<int>(enemies_.size()); }
    int aliveEnemies() const {
        return static_cast<int>(std::count_if(enemies_.begin(), enemies_.end(), [](const std::shared_ptr<Enemy>& e) { return !e->isDead(); }));
    }
    bool isCleared() const { return aliveEnemies() == 0; }
    std::shared_ptr<Enemy> nearestEnemy(const Vec2& p) const {
        std::shared_ptr<Enemy> best;
        for (const auto& e : enemies_)
            if (!e->isDead() && (!best || e->position().distanceTo(p) < best->position().distanceTo(p))) best = e;
        if (!best) throw InvalidLevelException("На уровне нет живых врагов");
        return best;
    }
    double difficulty() const {
        double d = 0;
        for (const auto& e : enemies_) d += e->health() + e->damage() * 3;
        return d / (width_ * height_ / 100.0);
    }
};

// Описание: Достижение, открывающееся при достижении порога
class Achievement {
    std::string name_;
    int threshold_;
    bool unlocked_;

public:
    Achievement(std::string name, int threshold) : name_(std::move(name)), threshold_(threshold), unlocked_(false) {
        if (name_.empty() || threshold_ <= 0) throw InvalidProjectDataException("Некорректное достижение");
    }
    const std::string& name() const { return name_; }
    bool isUnlocked() const { return unlocked_; }
    bool check(int value) {
        if (!unlocked_ && value >= threshold_) unlocked_ = true;
        return unlocked_;
    }
    double progress(int value) const { return unlocked_ ? 1.0 : std::min(1.0, static_cast<double>(value) / threshold_); }
};

// Описание: Сохранение игры в текстовом виде
class SaveGame {
    int slot_;
    std::string playerName_;
    int level_;
    int gold_;

public:
    SaveGame(int slot, std::string playerName, int level, int gold)
        : slot_(slot), playerName_(std::move(playerName)), level_(level), gold_(gold) {
        if (slot_ < 0 || playerName_.empty() || level_ < 1 || gold_ < 0) throw SaveGameException("Некорректное сохранение");
    }
    int slot() const { return slot_; }
    const std::string& playerName() const { return playerName_; }
    int level() const { return level_; }
    int gold() const { return gold_; }
    static SaveGame fromPlayer(int slot, const Player& p) { return SaveGame(slot, p.name(), p.stats().level(), p.gold()); }
    std::string serialize() const {
        return std::to_string(slot_) + ";" + playerName_ + ";" + std::to_string(level_) + ";" + std::to_string(gold_);
    }
    static SaveGame deserialize(const std::string& s) {
        std::stringstream ss(s);
        std::string part;
        std::vector<std::string> parts;
        while (std::getline(ss, part, ';')) parts.push_back(part);
        if (parts.size() != 4) throw SaveGameException("Повреждённое сохранение");
        try {
            return SaveGame(std::stoi(parts[0]), parts[1], std::stoi(parts[2]), std::stoi(parts[3]));
        } catch (const std::logic_error&) {
            throw SaveGameException("Нечисловые данные в сохранении");
        }
    }
    void applyTo(Player& p) const {
        if (p.name() != playerName_) throw SaveGameException("Сохранение другого игрока");
        p.stats().gainXp(0);
        p.earnGold(gold_ > p.gold() ? gold_ - p.gold() : 0);
    }
};

// Описание: Таблица рекордов
class Leaderboard {
    size_t maxEntries_;
    std::vector<std::pair<std::string, int>> entries_;

public:
    explicit Leaderboard(size_t maxEntries = 10) : maxEntries_(maxEntries) {
        if (maxEntries_ == 0) throw InvalidProjectDataException("Размер таблицы должен быть положительным");
    }
    void submit(const std::string& name, int score) {
        if (name.empty() || score < 0) throw InvalidProjectDataException("Некорректный результат");
        entries_.emplace_back(name, score);
        std::stable_sort(entries_.begin(), entries_.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        if (entries_.size() > maxEntries_) entries_.pop_back();
    }
    int rankOf(const std::string& name) const {
        for (size_t i = 0; i < entries_.size(); ++i)
            if (entries_[i].first == name) return static_cast<int>(i) + 1;
        return -1;
    }
    int bestScore() const { return entries_.empty() ? 0 : entries_.front().second; }
    int size() const { return static_cast<int>(entries_.size()); }
    double averageScore() const {
        if (entries_.empty()) return 0.0;
        double s = 0;
        for (const auto& e : entries_) s += e.second;
        return s / entries_.size();
    }
};

// Описание: Внутриигровой магазин
class Shop {
    std::string name_;
    double priceMultiplier_;
    std::vector<std::shared_ptr<Item>> stock_;

public:
    Shop(std::string name, double priceMultiplier = 1.0) : name_(std::move(name)), priceMultiplier_(priceMultiplier) {
        if (name_.empty() || priceMultiplier_ <= 0) throw InvalidProjectDataException("Некорректный магазин");
    }
    void stockItem(std::shared_ptr<Item> i) {
        if (!i) throw InvalidProjectDataException("Пустой предмет");
        stock_.push_back(std::move(i));
    }
    int stockCount() const { return static_cast<int>(stock_.size()); }
    int priceOf(const Item& i) const { return static_cast<int>(i.price() * priceMultiplier_); }
    void buy(Player& p, int itemId) {
        auto it = std::find_if(stock_.begin(), stock_.end(), [itemId](const std::shared_ptr<Item>& i) { return i->id() == itemId; });
        if (it == stock_.end()) throw InvalidPlayerActionException("Товара нет в наличии");
        int price = priceOf(**it);
        if (price > p.gold()) throw InsufficientResourcesException("Недостаточно золота");
        p.inventory().add(*it);
        p.spendGold(price);
        stock_.erase(it);
    }
    int sell(Player& p, int itemId) {
        auto item = p.inventory().take(itemId);
        int revenue = static_cast<int>(item->value() * 0.5);
        p.earnGold(revenue);
        stock_.push_back(item);
        return revenue;
    }
    void setMultiplier(double m) {
        if (m <= 0) throw InvalidProjectDataException("Некорректный множитель цен");
        priceMultiplier_ = m;
    }
};

// Описание: Мультиплеерная игровая сессия
class GameSession {
    int maxPlayers_;
    bool running_;
    std::shared_ptr<Level> level_;
    std::vector<std::shared_ptr<Player>> players_;

public:
    GameSession(std::shared_ptr<Level> level, int maxPlayers = 4) : maxPlayers_(maxPlayers), running_(false), level_(std::move(level)) {
        if (!level_ || maxPlayers_ <= 0) throw InvalidProjectDataException("Некорректная сессия");
    }
    int playerCount() const { return static_cast<int>(players_.size()); }
    bool isRunning() const { return running_; }
    void join(std::shared_ptr<Player> p) {
        if (!p) throw InvalidProjectDataException("Пустой игрок");
        if (playerCount() >= maxPlayers_) throw SessionFullException("Сессия заполнена");
        for (const auto& x : players_)
            if (x->id() == p->id()) throw SessionFullException("Игрок уже в сессии");
        players_.push_back(std::move(p));
    }
    void leave(int playerId) {
        auto it = std::find_if(players_.begin(), players_.end(), [playerId](const std::shared_ptr<Player>& p) { return p->id() == playerId; });
        if (it == players_.end()) throw InvalidPlayerActionException("Игрока нет в сессии");
        players_.erase(it);
    }
    void start() {
        if (players_.empty()) throw InvalidPlayerActionException("Нет игроков");
        running_ = true;
    }
    void stop() { running_ = false; }
    int alivePlayers() const {
        return static_cast<int>(std::count_if(players_.begin(), players_.end(), [](const std::shared_ptr<Player>& p) { return !p->isDead(); }));
    }
    bool isGameOver() const { return alivePlayers() == 0; }
    bool isVictory() const { return level_->isCleared() && alivePlayers() > 0; }
};

}  // namespace gamedev
