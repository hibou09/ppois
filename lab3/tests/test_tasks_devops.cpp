#include <cmath>

#include "gamedev/gamedev.hpp"
#include "test_framework.hpp"

using namespace gamedev;

static std::shared_ptr<Programmer> prog(int id = 1) { return std::make_shared<Programmer>(id, "Dev", 1000, 5, "C++"); }

TEST(task_lifecycle) {
    Task t(1, "Movement", 10);
    CHECK_THROWS(t.start(), InvalidTaskStateException);
    t.assignTo(prog());
    t.start();
    t.logHours(4);
    CHECK_NEAR(t.progress(), 0.4, 1e-9);
    CHECK_NEAR(t.remainingHours(), 6.0, 1e-9);
    CHECK_THROWS(t.complete(), InvalidTaskStateException);
    t.sendToReview();
    t.complete();
    CHECK(t.state() == TaskState::Done);
    CHECK_NEAR(t.progress(), 1.0, 1e-9);
    CHECK_THROWS(t.assignTo(prog(2)), InvalidTaskStateException);
}

TEST(task_overrun_and_validation) {
    Task t(1, "AI", 2);
    t.assignTo(prog());
    CHECK_THROWS(t.logHours(1), InvalidTaskStateException);
    t.start();
    t.logHours(3);
    CHECK(t.isOverrun());
    CHECK_THROWS(t.logHours(-1), InvalidProjectDataException);
    CHECK_THROWS(Task(1, "", 5), InvalidProjectDataException);
}

TEST(backlog_operations) {
    Backlog b;
    b.add(std::make_shared<Task>(1, "A", 5));
    b.add(std::make_shared<Task>(2, "B", 2));
    CHECK_THROWS(b.add(std::make_shared<Task>(1, "dup", 1)), InvalidProjectDataException);
    CHECK(b.size() == 2);
    CHECK_NEAR(b.totalEstimate(), 7.0, 1e-9);
    CHECK(b.unassignedCount() == 2);
    CHECK(b.pickNext()->id() == 2);
    CHECK(b.countByState(TaskState::Todo) == 2);
    b.remove(1);
    CHECK_THROWS(b.find(1), TaskNotFoundException);
    CHECK_THROWS(b.remove(1), TaskNotFoundException);
}

TEST(sprint_capacity_and_flow) {
    Sprint s(1, 10);
    auto t1 = std::make_shared<Task>(1, "A", 6);
    auto t2 = std::make_shared<Task>(2, "B", 6);
    CHECK_THROWS(s.start(), InvalidTaskStateException);
    s.addTask(t1);
    CHECK_THROWS(s.addTask(t2), InsufficientResourcesException);
    CHECK_NEAR(s.loadFactor(), 0.6, 1e-9);
    s.start();
    CHECK(s.isActive());
    CHECK_THROWS(s.addTask(std::make_shared<Task>(3, "C", 1)), InvalidTaskStateException);
    CHECK(s.finish() == 0);
    CHECK_THROWS(s.finish(), InvalidTaskStateException);
}

TEST(sprint_velocity) {
    Sprint s(1, 20);
    auto t = std::make_shared<Task>(1, "A", 8);
    t->assignTo(prog());
    t->start();
    t->sendToReview();
    t->complete();
    s.addTask(t);
    CHECK_NEAR(s.velocity(), 8.0, 1e-9);
    CHECK(s.completedCount() == 1);
}

TEST(bug_lifecycle) {
    Bug b(1, "Crash", Severity::Critical, nullptr);
    CHECK(b.isBlocking());
    CHECK_THROWS(b.close(), InvalidTaskStateException);
    b.fix();
    CHECK(!b.isBlocking());
    b.close();
    CHECK(b.status() == BugStatus::Closed);
    b.reopen();
    CHECK(b.status() == BugStatus::Open);
    CHECK_THROWS(b.reopen(), InvalidTaskStateException);
}

TEST(bug_tracker_counts) {
    BugTracker bt;
    auto qa = std::make_shared<QATester>(5, "Kate", 800, 5);
    bt.report("Typo", Severity::Minor, qa);
    auto crit = bt.report("Crash", Severity::Critical, qa);
    CHECK(bt.total() == 2);
    CHECK(bt.openCount() == 2);
    CHECK(bt.criticalOpen() == 1);
    CHECK(qa->bugsFound() == 2);
    bt.resolve(crit->id());
    CHECK(bt.criticalOpen() == 0);
    CHECK(bt.countBySeverity(Severity::Minor) == 1);
    CHECK_THROWS(bt.find(99), BugNotFoundException);
}

TEST(budget_rules) {
    Budget b(1000);
    b.spend(300);
    CHECK_NEAR(b.remaining(), 700.0, 1e-9);
    CHECK_THROWS(b.spend(800), BudgetExceededException);
    CHECK_THROWS(b.spend(-1), InvalidProjectDataException);
    b.refund(100);
    CHECK_NEAR(b.spent(), 200.0, 1e-9);
    CHECK_THROWS(b.refund(500), InvalidProjectDataException);
    b.increase(500);
    CHECK_NEAR(b.total(), 1500.0, 1e-9);
    CHECK(!b.isAtRisk(0.5));
    CHECK_THROWS(Budget(-1), InvalidProjectDataException);
}

TEST(milestone_and_schedule) {
    Schedule sc(0);
    sc.add(Milestone("Alpha", 30));
    sc.add(Milestone("Beta", 60));
    CHECK_THROWS(sc.add(Milestone("Alpha", 90)), InvalidProjectDataException);
    CHECK(sc.nextMilestone(10).name() == "Alpha");
    CHECK(sc.reach("Alpha", 25));
    CHECK_THROWS(sc.reach("Alpha", 26), InvalidTaskStateException);
    CHECK(sc.nextMilestone(26).name() == "Beta");
    CHECK(sc.overdueCount(70) == 1);
    CHECK_NEAR(sc.completionRate(), 0.5, 1e-9);
    CHECK(!sc.reach("Beta", 100));
    CHECK_THROWS(sc.nextMilestone(200), InvalidProjectDataException);
    CHECK_THROWS(sc.find("none"), InvalidProjectDataException);
}

TEST(repository_branches_and_commits) {
    Repository r("game");
    auto p = prog();
    r.commit(p, "init", 100);
    r.commit(p, "movement", 700);
    CHECK(r.commitCount() == 2);
    CHECK(r.commitsBy(p->id()) == 2);
    CHECK(r.totalLinesChanged() == 800);
    r.createBranch("feature");
    CHECK_THROWS(r.createBranch("feature"), InvalidProjectDataException);
    r.checkout("feature");
    CHECK(r.currentBranch() == "feature");
    CHECK_THROWS(r.mergeBranch("feature"), InvalidProjectDataException);
    r.checkout("main");
    r.mergeBranch("feature");
    CHECK(r.branchCount() == 1);
    CHECK_THROWS(r.checkout("feature"), InvalidProjectDataException);
}

TEST(commit_validation) {
    CHECK_THROWS(Commit("abcdef123", nullptr, "msg", 1), InvalidProjectDataException);
    Commit c("abcdef123", prog(), "Fix", 600);
    CHECK(c.isLarge());
    CHECK(c.summary() == "abcdef1 Fix");
}

TEST(build_system_rules) {
    auto repo = std::make_shared<Repository>("g");
    BuildSystem bs(repo);
    BugTracker bt;
    CHECK_THROWS(bs.build("PC", bt), BuildFailedException);  // пустой репозиторий
    repo->commit(prog(), "init", 100);
    CHECK_THROWS(bs.build("Switch", bt), BuildFailedException);  // платформа не поддерживается
    bt.report("Crash", Severity::Critical, nullptr);
    CHECK_THROWS(bs.build("PC", bt), BuildFailedException);  // критический баг
    bt.resolve(1);
    Build b = bs.build("PC", bt);
    CHECK(b.isValid());
    CHECK(b.isFast());
    CHECK(bs.buildsRun() == 1);
    bs.addPlatform("Switch");
    CHECK(bs.supports("Switch"));
    CHECK_THROWS(bs.addPlatform("Switch"), InvalidProjectDataException);
    CHECK(b.label().find("PC-") == 0);
}

TEST(release_publication) {
    Build b(1, "PC", "1.0.0", 100);
    Release r(b);
    CHECK_THROWS(r.publish(10), InvalidTaskStateException);  // нет заметок
    r.addNote("First release");
    r.publish(10);
    CHECK(r.isPublished());
    CHECK(r.day() == 10);
    CHECK_THROWS(r.publish(11), InvalidTaskStateException);
    CHECK_THROWS(r.addNote("late"), InvalidTaskStateException);
    CHECK(r.changelog().find("First release") != std::string::npos);
    CHECK_THROWS(Release{Build()}, InvalidProjectDataException);
}
