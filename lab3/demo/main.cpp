// Мини-демо: жизненный цикл разработки игры от найма команды до релиза и боя в готовой игре.
#include <iostream>

#include "gamedev/gamedev.hpp"

using namespace gamedev;

static void section(const std::string& title) { std::cout << "\n=== " << title << " ===\n"; }

int main() {
    try {
        section("1. Студия и команда");
        Studio studio("Pixel Forge", 100000);
        auto team = std::make_shared<Team>("Core", 6);
        auto dev = std::make_shared<Programmer>(1, "Ivan", 3000, 7, "C++");
        auto designer = std::make_shared<Designer>(2, "Anna", 2500, 6, "level design");
        auto artist = std::make_shared<Artist>(3, "Oleg", 2200, 5, "pixel art");
        auto qa = std::make_shared<QATester>(4, "Kate", 1800, 8);
        for (auto& e : std::vector<std::shared_ptr<Employee>>{dev, designer, artist, qa}) {
            team->addMember(e);
            studio.hire(e);
        }
        std::cout << "В команде " << team->size() << " чел., средний навык " << team->averageSkill() << "\n";

        section("2. Проект, бэклог и спринт");
        auto project = std::make_shared<GameProject>("Dungeon Quest", "RPG", 60000, team);
        studio.startProject(project);
        project->backlog().add(std::make_shared<Task>(1, "Движение героя", 16));
        project->backlog().add(std::make_shared<Task>(2, "Боевая система", 24));
        project->backlog().add(std::make_shared<Task>(3, "Первый уровень", 20));
        Sprint sprint(1, 80);
        for (int id = 1; id <= 3; ++id) sprint.addTask(project->backlog().find(id));
        sprint.start();
        for (int id = 1; id <= 3; ++id) {
            auto t = project->backlog().find(id);
            t->assignTo(id == 3 ? std::static_pointer_cast<Employee>(designer) : std::static_pointer_cast<Employee>(dev));
            t->start();
            t->logHours(t->estimateHours());
            t->sendToReview();
            t->complete();
        }
        std::cout << "Спринт завершён, выполнено задач: " << sprint.finish() << ", velocity = " << sprint.velocity() << " ч\n";

        section("3. Ассеты, баги и сборка");
        project->assets().add(std::make_shared<Texture>(1, "dungeon_wall", 512, 512));
        project->assets().add(std::make_shared<Model3D>(2, "hero", 20000));
        project->assets().add(std::make_shared<AudioClip>(3, "battle_theme", 120));
        std::cout << "Ассетов: " << project->assets().count() << ", память: " << project->assets().totalMemoryKb() << " KB\n";
        project->repository()->commit(dev, "Add movement and combat", 900);
        auto crash = project->bugs().report("Краш при загрузке уровня", Severity::Critical, qa);
        BuildSystem ci(project->repository());
        try {
            ci.build("PC", project->bugs());
        } catch (const BuildFailedException& e) {
            std::cout << "Сборка отклонена: " << e.what() << "\n";
        }
        project->bugs().resolve(crash->id());
        Build build = ci.build("PC", project->bugs());
        std::cout << "Собран билд " << build.label() << " за " << build.durationSec() << " с\n";

        section("4. Релиз и продажи");
        Release release(build);
        release.addNote("Первый уровень и боевая система");
        release.publish(30);
        std::cout << release.changelog();
        StoreListing listing("Dungeon Quest", 15.0);
        MarketingCampaign campaign("Launch", 5000, 4.0);
        long reach = campaign.run(2000);
        listing.sell(static_cast<int>(campaign.expectedBuyers(0.02)));
        listing.addReview(PlayerReview("player1", 5, "Отличная игра"));
        listing.addReview(PlayerReview("player2", 3, "Есть баги"));
        std::cout << "Охват " << reach << ", продано " << listing.copiesSold() << ", выручка " << listing.revenue()
                  << ", рейтинг " << listing.averageRating() << "\n";
        studio.receiveRevenue(listing.revenue());

        section("5. Игра: бой, квест, магазин");
        auto level = std::make_shared<Level>(1, 100, 100);
        auto goblin = std::make_shared<Enemy>("Гоблин", 40, 6, 120, Vec2(10, 10));
        auto dragon = std::make_shared<Boss>("Дракон", 120, 15, 400, Vec2(50, 50));
        level->addEnemy(goblin);
        level->addEnemy(dragon);
        auto hero = std::make_shared<Player>(1, "Герой", 200);
        GameSession session(level, 2);
        session.join(hero);
        session.start();

        Shop shop("Кузнец");
        shop.stockItem(std::make_shared<Weapon>(10, "Стальной меч", 100, 4, 18, 30));
        shop.stockItem(std::make_shared<Armor>(11, "Кольчуга", 120, 9, 4, 20));
        shop.buy(*hero, 10);
        hero->equipWeapon(std::dynamic_pointer_cast<Weapon>(hero->inventory().find(10)));
        std::cout << "Герой купил меч, золота осталось " << hero->gold() << "\n";

        NPC elder("Старейшина");
        elder.giveQuest(std::make_shared<Quest>(1, "Победить гоблина", 1, 50, 30));
        auto quest = elder.offerQuest();
        while (!goblin->isDead()) hero->attack(*goblin);
        quest->advance();
        quest->claimReward(*hero);
        std::cout << "Гоблин побеждён, уровень героя " << hero->stats().level() << ", золото " << hero->gold() << "\n";

        hero->inventory().add(std::make_shared<Potion>(20, "Зелье", 25, 50, 3));
        while (!dragon->isDead()) {
            hero->attack(*dragon);
            if (!dragon->isDead()) {
                dragon->attackPlayer(*hero);
                if (hero->stats().healthRatio() < 0.4) hero->drinkPotion(20);
            }
        }
        std::cout << "Дракон повержен (фаза " << dragon->phase() << "), победа: " << (session.isVictory() ? "да" : "нет") << "\n";

        Leaderboard board(5);
        board.submit(hero->name(), hero->stats().level() * 1000 + hero->gold());
        std::cout << "Место в таблице рекордов: " << board.rankOf(hero->name()) << ", счёт " << board.bestScore() << "\n";
        SaveGame save = SaveGame::fromPlayer(1, *hero);
        std::cout << "Сохранение: " << save.serialize() << "\n";

        section("Итог");
        std::cout << "Касса студии: " << studio.cash() << ", готовность проекта: " << project->readiness() * 100 << "%\n";
    } catch (const GameDevException& e) {
        std::cerr << "Ошибка предметной области: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
