# Лабораторная работа №3. Предметная область: «Разработка игр»

Объектная модель игровой студии на C++17: команда, планирование, ассеты, сборка и релиз, сама игра (бой, квесты, инвентарь, магазин, сессия) и продажи. Сборка: `mkdir build && cd build && cmake .. && make`, затем `./unit_tests` и `./demo`.

Формат строки: `Класс | число полей | число методов | связанные классы`.

| Класс | Поля | Методы | Ассоциации (связанные классы) |
| ----- | ---- | ------ | ----------------------------- |
| Achievement | 3 | 2 | — |
| Animation | 3 | 3 | Asset, License |
| Armor | 2 | 3 | Item |
| Artist | 2 | 2 | Employee |
| Asset | 4 | 5 | License |
| AssetLibrary | 3 | 8 | Asset |
| AudioClip | 2 | 3 | Asset, License |
| Backlog | 2 | 8 | Task |
| Boss | 3 | 3 | Enemy, Vec2 |
| Budget | 2 | 5 | — |
| Bug | 5 | 5 | QATester |
| BugTracker | 2 | 7 | Bug, QATester |
| Build | 4 | 3 | — |
| BuildSystem | 3 | 4 | BugTracker, Build, Repository |
| Commit | 4 | 2 | Programmer |
| Designer | 3 | 3 | Employee |
| Dialogue | 2 | 5 | — |
| Employee | 5 | 6 | — |
| Enemy | 5 | 4 | Player, Vec2 |
| GameProject | 10 | 9 | AssetLibrary, Backlog, Budget, BugTracker, Repository, Schedule, Team |
| GameSession | 4 | 8 | Level, Player |
| Inventory | 3 | 9 | Item |
| Item | 4 | 2 | — |
| Leaderboard | 2 | 5 | — |
| Level | 5 | 7 | Enemy, Vec2 |
| License | 3 | 2 | — |
| MarketingCampaign | 4 | 3 | Budget |
| Milestone | 4 | 2 | — |
| Model3D | 2 | 3 | Asset, License |
| NPC | 4 | 3 | Dialogue, Player, Quest, Vec2 |
| Player | 9 | 15 | Armor, Enemy, Inventory, PlayerStats, Potion, Skill, Vec2, Weapon |
| PlayerReview | 4 | 1 | — |
| PlayerStats | 6 | 7 | — |
| Potion | 2 | 3 | Item |
| Producer | 3 | 3 | Employee, Team |
| Programmer | 3 | 3 | Employee |
| PublishingContract | 4 | 3 | — |
| QATester | 2 | 3 | Employee |
| Quest | 7 | 5 | Player |
| Release | 5 | 3 | Build |
| Repository | 4 | 9 | Commit, Programmer |
| SaveGame | 4 | 4 | Player |
| Schedule | 2 | 6 | Milestone |
| Shop | 3 | 6 | Item, Player |
| Skill | 5 | 4 | — |
| SoundEngineer | 2 | 2 | Employee |
| Sprint | 5 | 6 | Task |
| StoreListing | 4 | 7 | PlayerReview |
| Studio | 4 | 8 | Employee, GameProject |
| Task | 6 | 7 | Employee |
| Team | 3 | 9 | Employee |
| Texture | 2 | 3 | Asset, License |
| Vec2 | 2 | 5 | — |
| Weapon | 3 | 6 | Item |

### Исключения (20)

- GameDevException
- InvalidProjectDataException
- BudgetExceededException
- TaskNotFoundException
- InvalidTaskStateException
- TeamCapacityException
- EmployeeNotFoundException
- AssetNotFoundException
- InvalidAssetException
- LicenseExpiredException
- BuildFailedException
- BugNotFoundException
- InventoryFullException
- InsufficientResourcesException
- InvalidLevelException
- PlayerDeadException
- QuestStateException
- SaveGameException
- SessionFullException
- InvalidPlayerActionException

### Итоговая статистика

| Показатель | Значение |
| ---------- | -------- |
| Классы | 54 |
| Поля | 198 |
| Поведения | 262 |
| Ассоциации | 71 |
| Исключения | 20 |
