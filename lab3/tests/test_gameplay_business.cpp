#include <cmath>

#include "gamedev/gamedev.hpp"
#include "test_framework.hpp"

using namespace gamedev;

TEST(vec2_math) {
    Vec2 a(0, 0), b(3, 4);
    CHECK_NEAR(a.distanceTo(b), 5.0, 1e-9);
    CHECK(a.plus(b).equals(b));
    CHECK(b.scaled(2).equals(Vec2(6, 8)));
    CHECK_NEAR(b.lengthSquared(), 25.0, 1e-9);
}

TEST(weapon_durability) {
    Weapon w(1, "Sword", 100, 3, 10, 2);
    CHECK(w.attackPower() == 10);
    w.wear(2);
    CHECK(w.isBroken());
    CHECK_THROWS(w.attackPower(), InvalidPlayerActionException);
    w.repair();
    CHECK(!w.isBroken());
    w.enchant(5);
    CHECK(w.damage() == 15);
    CHECK_THROWS(w.enchant(0), InvalidProjectDataException);
}

TEST(armor_absorbs_damage) {
    Armor a(2, "Plate", 200, 10, 6, 2);
    CHECK(a.absorb(10) == 4);
    CHECK(a.absorb(3) == 0);
    CHECK(a.isBroken());
    CHECK(a.absorb(10) == 10);
    a.repair(5);
    CHECK(!a.isBroken());
}

TEST(potion_doses) {
    Potion p(3, "Heal", 20, 30, 1);
    CHECK(p.drink() == 30);
    CHECK(p.isEmpty());
    CHECK_THROWS(p.drink(), InvalidPlayerActionException);
    p.refill(2);
    CHECK(p.doses() == 2);
}

TEST(item_discount) {
    Weapon w(1, "Sword", 100, 3, 10, 5);
    w.discount(25);
    CHECK_NEAR(w.price(), 75.0, 1e-9);
    CHECK_THROWS(w.discount(100), InvalidProjectDataException);
}

TEST(inventory_limits) {
    Inventory inv(2, 10.0);
    inv.add(std::make_shared<Weapon>(1, "Sword", 100, 4, 10, 5));
    CHECK_THROWS(inv.add(std::make_shared<Armor>(2, "Heavy", 100, 7, 5, 5)), InventoryFullException);  // вес
    inv.add(std::make_shared<Potion>(3, "Heal", 20, 30, 1));
    CHECK(inv.isFull());
    CHECK_THROWS(inv.add(std::make_shared<Potion>(4, "Heal2", 20, 30, 1)), InventoryFullException);  // слоты
    CHECK(inv.countByType("Potion") == 1);
    CHECK_NEAR(inv.totalWeight(), 4.2, 1e-9);
    inv.sortByValue();
    auto taken = inv.take(1);
    CHECK(taken->name() == "Sword");
    CHECK_THROWS(inv.find(1), InvalidPlayerActionException);
}

TEST(stats_leveling) {
    PlayerStats s;
    CHECK(!s.gainXp(50));
    CHECK(s.gainXp(60));
    CHECK(s.level() == 2);
    CHECK(s.xp() == 10);
    CHECK(s.maxHealth() == 110);
    s.takeDamage(1000);
    CHECK(!s.isAlive());
    s.heal(20);
    CHECK(s.health() == 20);
    CHECK_THROWS(s.spendMana(999), InsufficientResourcesException);
    CHECK_THROWS(s.gainXp(-1), InvalidProjectDataException);
}

TEST(skill_cooldown) {
    Skill sk("Fireball", 10, 30, 2);
    CHECK(sk.use() == 30);
    CHECK_THROWS(sk.use(), InvalidPlayerActionException);
    sk.tick();
    CHECK(!sk.isReady());
    sk.tick();
    CHECK(sk.isReady());
    sk.upgrade();
    CHECK(sk.power() == 37);
}

TEST(player_combat_and_xp) {
    Player p(1, "Hero");
    p.equipWeapon(std::make_shared<Weapon>(1, "Sword", 50, 3, 20, 10));
    Enemy goblin("Goblin", 30, 5, 100);
    int dmg = p.attack(goblin);
    CHECK(dmg == 25);
    CHECK(!goblin.isDead());
    p.attack(goblin);
    CHECK(goblin.isDead());
    CHECK(p.stats().level() == 2);
    CHECK(p.gold() == 50);
    CHECK_THROWS(p.attack(goblin), InvalidPlayerActionException);
}

TEST(player_takes_hit_with_armor_and_dies) {
    Player p(1, "Hero");
    p.equipArmor(std::make_shared<Armor>(2, "Mail", 100, 8, 3, 5));
    CHECK(p.takeHit(10) == 7);
    p.stats().takeDamage(1000);
    CHECK(p.isDead());
    CHECK_THROWS(p.takeHit(1), PlayerDeadException);
    CHECK_THROWS(p.move(Vec2(1, 1)), PlayerDeadException);
    p.respawn();
    CHECK(!p.isDead());
}

TEST(player_drinks_potion) {
    Player p(1, "Hero");
    p.inventory().add(std::make_shared<Potion>(5, "Heal", 20, 30, 1));
    p.stats().takeDamage(50);
    p.drinkPotion(5);
    CHECK(p.stats().health() == 80);
    CHECK_THROWS(p.drinkPotion(5), InvalidPlayerActionException);  // зелье израсходовано и удалено
    p.inventory().add(std::make_shared<Weapon>(6, "Sword", 10, 1, 5, 5));
    CHECK_THROWS(p.drinkPotion(6), InvalidPlayerActionException);
}

TEST(player_skills_and_gold) {
    Player p(1, "Hero", 10);
    p.learnSkill(Skill("Slash", 5, 15, 1));
    CHECK_THROWS(p.learnSkill(Skill("Slash", 5, 15, 1)), InvalidPlayerActionException);
    CHECK(p.castSkill("Slash") == 20);
    CHECK_THROWS(p.castSkill("Slash"), InvalidPlayerActionException);
    p.endTurn();
    CHECK(p.castSkill("Slash") == 20);
    CHECK_THROWS(p.castSkill("Unknown"), InvalidPlayerActionException);
    CHECK_THROWS(p.spendGold(100), InsufficientResourcesException);
    p.spendGold(10);
    CHECK(p.gold() == 0);
}

TEST(boss_phases) {
    Boss b("Dragon", 100, 10, 500);
    CHECK(b.phase() == 1);
    CHECK(b.attackDamage() == 10);
    b.takeDamage(40);
    CHECK(b.phase() == 2);
    b.takeDamage(30);
    CHECK(b.phase() == 3);
    b.takeDamage(20);
    CHECK(b.isEnraged());
    CHECK(b.attackDamage() == 10 * 3 * 2);
    b.takeDamage(100);
    CHECK(b.isDead());
}

TEST(enemy_ai) {
    Player p(1, "Hero");
    Enemy e("Orc", 50, 8, 10, Vec2(10, 0));
    CHECK(e.canSee(p, 15));
    CHECK(!e.canSee(p, 5));
    e.moveTowards(p.position(), 4);
    CHECK_NEAR(e.position().x(), 6.0, 1e-9);
    e.moveTowards(p.position(), 100);
    CHECK_NEAR(e.position().x(), 0.0, 1e-9);
    CHECK(e.attackPlayer(p) == 8);
}

TEST(dialogue_flow) {
    Dialogue d;
    CHECK_THROWS(d.next(), InvalidPlayerActionException);
    d.addLine("Hello");
    d.addLine("Take this quest");
    CHECK(d.next() == "Hello");
    CHECK(d.hasMore());
    d.next();
    CHECK(!d.hasMore());
    d.reset();
    CHECK(d.hasMore());
    CHECK_THROWS(d.addLine(""), InvalidProjectDataException);
}

TEST(quest_lifecycle_and_reward) {
    Quest q(1, "Kill rats", 3, 150, 40);
    Player p(1, "Hero");
    CHECK_THROWS(q.advance(), QuestStateException);
    q.start();
    CHECK_THROWS(q.start(), QuestStateException);
    q.advance(1);
    CHECK_NEAR(q.percent(), 100.0 / 3, 1e-9);
    CHECK_THROWS(q.claimReward(p), QuestStateException);
    q.advance(5);
    CHECK(q.state() == QuestState::Completed);
    q.claimReward(p);
    CHECK(p.gold() == 40);
    CHECK(p.stats().level() == 2);
    Quest q2(2, "Escort", 1, 0, 0);
    q2.start();
    q2.fail();
    CHECK(q2.state() == QuestState::Failed);
}

TEST(npc_offers_quest) {
    NPC npc("Elder", Vec2(5, 5));
    CHECK(!npc.hasQuest());
    CHECK_THROWS(npc.offerQuest(), QuestStateException);
    npc.giveQuest(std::make_shared<Quest>(1, "Q", 1, 1, 1));
    auto q = npc.offerQuest();
    CHECK(q->state() == QuestState::Active);
    Player p(1, "Hero");
    CHECK(!npc.isNear(p, 3));
    p.move(Vec2(4, 4));
    CHECK(npc.isNear(p, 3));
}

TEST(level_enemies_and_bounds) {
    Level lv(1, 100, 100, Vec2(1, 1));
    CHECK_THROWS(lv.addEnemy(std::make_shared<Enemy>("Far", 10, 1, 1, Vec2(500, 500))), InvalidLevelException);
    CHECK_THROWS(lv.nearestEnemy(Vec2(0, 0)), InvalidLevelException);
    auto e1 = std::make_shared<Enemy>("A", 10, 1, 1, Vec2(10, 10));
    auto e2 = std::make_shared<Enemy>("B", 10, 1, 1, Vec2(50, 50));
    lv.addEnemy(e1);
    lv.addEnemy(e2);
    CHECK(lv.enemyCount() == 2);
    CHECK(lv.nearestEnemy(Vec2(0, 0))->name() == "A");
    e1->takeDamage(100);
    CHECK(lv.aliveEnemies() == 1);
    CHECK(!lv.isCleared());
    e2->takeDamage(100);
    CHECK(lv.isCleared());
    CHECK(lv.difficulty() > 0);
    CHECK_THROWS(Level(0, 10, 10), InvalidLevelException);
}

TEST(achievement_unlock) {
    Achievement a("Slayer", 10);
    CHECK_NEAR(a.progress(5), 0.5, 1e-9);
    CHECK(!a.check(9));
    CHECK(a.check(10));
    CHECK(a.isUnlocked());
    CHECK_NEAR(a.progress(0), 1.0, 1e-9);
}

TEST(save_game_roundtrip_and_errors) {
    Player p(1, "Hero", 77);
    SaveGame s = SaveGame::fromPlayer(2, p);
    std::string text = s.serialize();
    SaveGame r = SaveGame::deserialize(text);
    CHECK(r.slot() == 2);
    CHECK(r.playerName() == "Hero");
    CHECK(r.gold() == 77);
    CHECK_THROWS(SaveGame::deserialize("broken"), SaveGameException);
    CHECK_THROWS(SaveGame::deserialize("a;b;c;d"), SaveGameException);
    CHECK_THROWS(SaveGame(-1, "x", 1, 0), SaveGameException);
    Player fresh(2, "Hero");
    r.applyTo(fresh);
    CHECK(fresh.gold() == 77);
    Player other(3, "Other");
    CHECK_THROWS(r.applyTo(other), SaveGameException);
}

TEST(leaderboard_ranking) {
    Leaderboard lb(3);
    lb.submit("A", 100);
    lb.submit("B", 300);
    lb.submit("C", 200);
    lb.submit("D", 50);
    CHECK(lb.size() == 3);
    CHECK(lb.rankOf("B") == 1);
    CHECK(lb.rankOf("D") == -1);
    CHECK(lb.bestScore() == 300);
    CHECK_NEAR(lb.averageScore(), 200.0, 1e-9);
    CHECK_THROWS(lb.submit("", 5), InvalidProjectDataException);
}

TEST(shop_buy_and_sell) {
    Shop shop("Smith", 2.0);
    shop.stockItem(std::make_shared<Weapon>(1, "Sword", 50, 3, 10, 5));
    Player p(1, "Hero", 120);
    CHECK(shop.priceOf(*std::make_shared<Weapon>(9, "X", 50, 1, 1, 1)) == 100);
    shop.buy(p, 1);
    CHECK(p.gold() == 20);
    CHECK(shop.stockCount() == 0);
    CHECK_THROWS(shop.buy(p, 1), InvalidPlayerActionException);
    int income = shop.sell(p, 1);
    CHECK(income == 25);
    CHECK(shop.stockCount() == 1);
    Player poor(2, "Poor", 1);
    CHECK_THROWS(shop.buy(poor, 1), InsufficientResourcesException);
    CHECK_THROWS(shop.setMultiplier(0), InvalidProjectDataException);
}

TEST(game_session_flow) {
    auto lv = std::make_shared<Level>(1, 50, 50);
    GameSession s(lv, 2);
    CHECK_THROWS(s.start(), InvalidPlayerActionException);
    auto a = std::make_shared<Player>(1, "A");
    auto b = std::make_shared<Player>(2, "B");
    s.join(a);
    CHECK_THROWS(s.join(a), SessionFullException);
    s.join(b);
    CHECK_THROWS(s.join(std::make_shared<Player>(3, "C")), SessionFullException);
    s.start();
    CHECK(s.isRunning());
    CHECK(s.isVictory());  // на уровне нет врагов
    a->stats().takeDamage(1000);
    CHECK(s.alivePlayers() == 1);
    b->stats().takeDamage(1000);
    CHECK(s.isGameOver());
    CHECK(!s.isVictory());
    s.leave(1);
    CHECK_THROWS(s.leave(1), InvalidPlayerActionException);
}

TEST(review_and_store_listing) {
    StoreListing store("Game", 20.0);
    store.sell(100);
    CHECK_NEAR(store.revenue(), 2000.0, 1e-9);
    CHECK_THROWS(store.sell(0), InvalidProjectDataException);
    CHECK(store.averageRating() == 0.0);
    store.addReview(PlayerReview("a", 5, "great"));
    store.addReview(PlayerReview("b", 2, "meh"));
    CHECK_NEAR(store.averageRating(), 3.5, 1e-9);
    CHECK_NEAR(store.positiveShare(), 0.5, 1e-9);
    CHECK_THROWS(PlayerReview("c", 7, "x"), InvalidProjectDataException);
    CHECK(PlayerReview("d", 4, "ok").isRecommended());
    store.setPrice(10.0);
    CHECK_NEAR(store.price(), 10.0, 1e-9);
}

TEST(marketing_campaign) {
    MarketingCampaign mc("Launch", 1000, 5.0);
    CHECK(mc.run(100) == 20000);
    CHECK(mc.expectedBuyers(0.1) == 2000);
    CHECK_NEAR(mc.costPerReach(), 100.0 / 20000.0, 1e-12);
    CHECK_THROWS(mc.run(2000), BudgetExceededException);
    CHECK_THROWS(mc.expectedBuyers(2.0), InvalidProjectDataException);
}

TEST(publishing_contract) {
    PublishingContract c("BigPub", 0.3, 5000);
    CHECK_NEAR(c.publisherCut(1000), 0.0, 1e-9);
    CHECK_NEAR(c.developerIncome(1000), 1000.0, 1e-9);
    c.sign();
    CHECK_THROWS(c.sign(), InvalidTaskStateException);
    CHECK_NEAR(c.publisherCut(1000), 300.0, 1e-9);
    CHECK_NEAR(c.developerIncome(1000), 5700.0, 1e-9);
    CHECK_THROWS(PublishingContract("P", 1.5, 0), InvalidProjectDataException);
}

TEST(game_project_and_studio) {
    auto team = std::make_shared<Team>("Core", 5);
    team->addMember(std::make_shared<Programmer>(1, "Dev", 1000, 5, "C++"));
    team->addMember(std::make_shared<Artist>(2, "Art", 800, 5, "pixel"));
    auto proj = std::make_shared<GameProject>("Quest", "RPG", 10000, team);
    CHECK(proj->readiness() == 0.0);
    proj->backlog().add(std::make_shared<Task>(1, "A", 5));
    proj->backlog().add(std::make_shared<Task>(2, "B", 5));
    auto t = proj->backlog().find(1);
    t->assignTo(team->findMember(1));
    t->start();
    t->sendToReview();
    t->complete();
    CHECK_NEAR(proj->readiness(), 0.5, 1e-9);
    CHECK(!proj->isReadyForRelease());
    proj->payMonthlySalaries();
    CHECK_NEAR(proj->budget().spent(), 1800.0, 1e-9);
    proj->advanceDay(3);
    CHECK(proj->day() == 3);
    CHECK_THROWS(proj->advanceDay(0), InvalidProjectDataException);

    Studio studio("Indie", 20000);
    studio.hire(team->findMember(1));
    CHECK_THROWS(studio.hire(team->findMember(1)), InvalidProjectDataException);
    studio.startProject(proj);
    CHECK_NEAR(studio.cash(), 10000.0, 1e-9);
    auto big = std::make_shared<GameProject>("Huge", "MMO", 1e9, team);
    CHECK_THROWS(studio.startProject(big), BudgetExceededException);
    CHECK_NEAR(studio.monthlyPayroll(), 1300.0, 1e-9);
    CHECK(studio.runwayMonths() == 7);
    studio.receiveRevenue(500);
    studio.fire(1);
    CHECK_THROWS(studio.fire(1), EmployeeNotFoundException);
    CHECK(studio.projectCount() == 1);
}
