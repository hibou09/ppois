#include <cmath>

#include "gamedev/gamedev.hpp"
#include "test_framework.hpp"

using namespace gamedev;

TEST(employee_rejects_invalid_data) {
    CHECK_THROWS(Programmer(1, "", 1000, 5, "C++"), InvalidProjectDataException);
    CHECK_THROWS(Programmer(1, "Ivan", 1000, 11, "C++"), InvalidProjectDataException);
    CHECK_THROWS(Programmer(-1, "Ivan", 1000, 5, "C++"), InvalidProjectDataException);
}

TEST(programmer_writes_code_and_works) {
    Programmer p(1, "Ivan", 2000, 5, "C++");
    CHECK(p.writeCode(8) == 8 * 8 * 5);
    CHECK(p.hoursWorked() == 8);
    CHECK_THROWS(p.writeCode(0), InvalidProjectDataException);
    CHECK_THROWS(p.writeCode(25), InvalidProjectDataException);
}

TEST(employee_raise_and_train) {
    Designer d(2, "Anna", 1000, 9, "levels");
    d.raiseSalary(10);
    CHECK_NEAR(d.salary(), 1100.0, 1e-9);
    d.train();
    d.train();
    CHECK(d.skill() == 10);
    CHECK_THROWS(d.raiseSalary(-5), InvalidProjectDataException);
}

TEST(designer_balance) {
    Designer d(2, "Anna", 1000, 3, "levels");
    CHECK(d.balanceDifficulty(5, 7));
    CHECK(!d.balanceDifficulty(1, 10));
    CHECK(d.inventMechanics(8) == 3);
}

TEST(artist_and_sound) {
    Artist a(3, "Oleg", 900, 4, "pixel");
    CHECK(a.drawAssets(4) == 4);
    CHECK_THROWS(a.changeStyle(""), InvalidProjectDataException);
    SoundEngineer s(4, "Max", 900, 6, "chiptune");
    CHECK(s.compose(3) == 18);
    CHECK_THROWS(s.compose(0), InvalidProjectDataException);
    CHECK_NEAR(s.mixQuality(), 60.0, 1e-9);
}

TEST(tester_efficiency) {
    QATester q(5, "Kate", 800, 10);
    CHECK(q.efficiency() == 0.0);
    CHECK(q.runTests(40) == 20);
    CHECK_NEAR(q.efficiency(), 0.5, 1e-9);
}

TEST(team_capacity_and_duplicates) {
    Team t("Core", 2);
    auto p1 = std::make_shared<Programmer>(1, "A", 1000, 5, "C++");
    auto p2 = std::make_shared<Artist>(2, "B", 800, 6, "pixel");
    auto p3 = std::make_shared<QATester>(3, "C", 700, 4);
    t.addMember(p1);
    CHECK_THROWS(t.addMember(p1), TeamCapacityException);
    t.addMember(p2);
    CHECK(t.isFull());
    CHECK_THROWS(t.addMember(p3), TeamCapacityException);
    CHECK(t.countByRole(Role::Artist) == 1);
    CHECK_NEAR(t.totalSalary(), 1800.0, 1e-9);
    CHECK_NEAR(t.averageSkill(), 5.5, 1e-9);
    t.removeMember(1);
    CHECK_THROWS(t.removeMember(1), EmployeeNotFoundException);
    CHECK_THROWS(t.findMember(99), EmployeeNotFoundException);
}

TEST(producer_approves_expenses) {
    Producer pr(6, "Boss", 3000, 8, 500.0);
    CHECK(pr.approveExpense(400));
    CHECK(!pr.approveExpense(600));
    CHECK(pr.decisionsMade() == 2);
    CHECK_THROWS(pr.evaluateTeam(), InvalidProjectDataException);
    auto team = std::make_shared<Team>("T", 3);
    team->addMember(std::make_shared<Programmer>(1, "A", 1000, 6, "C++"));
    pr.assignTeam(team);
    CHECK_NEAR(pr.evaluateTeam(), 6.0, 1e-9);
}

TEST(license_validity) {
    License l("studio", 2026, true);
    CHECK(l.isValid(2026));
    CHECK(!l.isValid(2027));
    l.renew(2);
    CHECK(l.isValid(2028));
    CHECK_THROWS(l.renew(0), InvalidAssetException);
}

TEST(texture_properties) {
    Texture t(1, "grass", 256, 256);
    CHECK(t.isPowerOfTwo());
    CHECK_NEAR(t.memoryFootprintKb(), 256.0, 1e-9);
    t.resize(100, 100);
    CHECK(!t.isPowerOfTwo());
    CHECK_THROWS(t.resize(0, 5), InvalidAssetException);
    CHECK_THROWS(Texture(2, "bad", -1, 5), InvalidAssetException);
}

TEST(model_simplify_and_rig) {
    Model3D m(2, "hero", 10000);
    m.simplify(0.5);
    CHECK(m.polygons() == 5000);
    m.addRig();
    CHECK(m.isRigged());
    CHECK_THROWS(m.addRig(), InvalidAssetException);
    CHECK_THROWS(m.simplify(1.5), InvalidAssetException);
}

TEST(audio_and_animation) {
    AudioClip c(3, "theme", 10.0);
    c.trim(5.0);
    CHECK_NEAR(c.durationSec(), 5.0, 1e-9);
    CHECK_THROWS(c.trim(20.0), InvalidAssetException);
    Animation a(4, "run", 24, 12.0, true);
    CHECK_NEAR(a.durationSec(), 2.0, 1e-9);
    a.changeSpeed(2.0);
    CHECK_NEAR(a.durationSec(), 1.0, 1e-9);
    a.toggleLooping();
    CHECK(!a.isLooping());
}

TEST(asset_license_expiry) {
    Texture t(1, "x", 16, 16, License("vendor", 2025));
    CHECK(!t.isUsable(2026));
    CHECK_THROWS(t.requireUsable(2026), LicenseExpiredException);
    t.renewLicense(3);
    t.requireUsable(2026);
}

TEST(asset_library_limits_and_lookup) {
    AssetLibrary lib("main", 300.0);
    lib.add(std::make_shared<Texture>(1, "a", 256, 256));
    CHECK_THROWS(lib.add(std::make_shared<Texture>(1, "dup", 16, 16)), InvalidAssetException);
    CHECK_THROWS(lib.add(std::make_shared<Texture>(2, "big", 256, 256)), InsufficientResourcesException);
    CHECK(lib.count() == 1);
    CHECK(lib.find(1)->name() == "a");
    CHECK_THROWS(lib.find(7), AssetNotFoundException);
    CHECK(lib.countByType("Texture") == 1);
    lib.remove(1);
    CHECK_THROWS(lib.remove(1), AssetNotFoundException);
}

TEST(asset_library_removes_expired) {
    AssetLibrary lib("main", 10000.0);
    lib.add(std::make_shared<Texture>(1, "old", 16, 16, License("v", 2020)));
    lib.add(std::make_shared<Texture>(2, "new", 16, 16, License("v", 2030)));
    CHECK(lib.removeExpired(2026) == 1);
    CHECK(lib.count() == 1);
}
