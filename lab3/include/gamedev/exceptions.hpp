#pragma once
#include <stdexcept>
#include <string>

namespace gamedev {

// Описание: Базовое исключение предметной области «Разработка игр»
class GameDevException : public std::runtime_error {
public:
    explicit GameDevException(const std::string& message) : std::runtime_error(message) {}
};

// Описание: Некорректные данные проекта, сотрудника или другой сущности
class InvalidProjectDataException : public GameDevException {
public:
    explicit InvalidProjectDataException(const std::string& m) : GameDevException(m) {}
};

// Описание: Превышение бюджета проекта или кампании
class BudgetExceededException : public GameDevException {
public:
    explicit BudgetExceededException(const std::string& m) : GameDevException(m) {}
};

// Описание: Задача не найдена в бэклоге или спринте
class TaskNotFoundException : public GameDevException {
public:
    explicit TaskNotFoundException(const std::string& m) : GameDevException(m) {}
};

// Описание: Недопустимый переход состояния задачи, бага или проекта
class InvalidTaskStateException : public GameDevException {
public:
    explicit InvalidTaskStateException(const std::string& m) : GameDevException(m) {}
};

// Описание: Команда переполнена или сотрудник уже состоит в ней
class TeamCapacityException : public GameDevException {
public:
    explicit TeamCapacityException(const std::string& m) : GameDevException(m) {}
};

// Описание: Сотрудник не найден
class EmployeeNotFoundException : public GameDevException {
public:
    explicit EmployeeNotFoundException(const std::string& m) : GameDevException(m) {}
};

// Описание: Игровой ассет не найден в библиотеке
class AssetNotFoundException : public GameDevException {
public:
    explicit AssetNotFoundException(const std::string& m) : GameDevException(m) {}
};

// Описание: Некорректные данные ассета
class InvalidAssetException : public GameDevException {
public:
    explicit InvalidAssetException(const std::string& m) : GameDevException(m) {}
};

// Описание: Лицензия на ассет истекла
class LicenseExpiredException : public GameDevException {
public:
    explicit LicenseExpiredException(const std::string& m) : GameDevException(m) {}
};

// Описание: Сборка билда завершилась ошибкой
class BuildFailedException : public GameDevException {
public:
    explicit BuildFailedException(const std::string& m) : GameDevException(m) {}
};

// Описание: Баг не найден в баг-трекере
class BugNotFoundException : public GameDevException {
public:
    explicit BugNotFoundException(const std::string& m) : GameDevException(m) {}
};

// Описание: Инвентарь игрока переполнен
class InventoryFullException : public GameDevException {
public:
    explicit InventoryFullException(const std::string& m) : GameDevException(m) {}
};

// Описание: Не хватает ресурсов (золото, очки навыков, часы спринта и т. п.)
class InsufficientResourcesException : public GameDevException {
public:
    explicit InsufficientResourcesException(const std::string& m) : GameDevException(m) {}
};

// Описание: Некорректный уровень или выход за границы уровня
class InvalidLevelException : public GameDevException {
public:
    explicit InvalidLevelException(const std::string& m) : GameDevException(m) {}
};

// Описание: Действие над уже погибшей сущностью
class PlayerDeadException : public GameDevException {
public:
    explicit PlayerDeadException(const std::string& m) : GameDevException(m) {}
};

// Описание: Недопустимое состояние квеста
class QuestStateException : public GameDevException {
public:
    explicit QuestStateException(const std::string& m) : GameDevException(m) {}
};

// Описание: Повреждённое или некорректное сохранение игры
class SaveGameException : public GameDevException {
public:
    explicit SaveGameException(const std::string& m) : GameDevException(m) {}
};

// Описание: Мультиплеерная сессия переполнена
class SessionFullException : public GameDevException {
public:
    explicit SessionFullException(const std::string& m) : GameDevException(m) {}
};

// Описание: Недопустимое игровое действие (сломанное оружие, пустой слот и т. п.)
class InvalidPlayerActionException : public GameDevException {
public:
    explicit InvalidPlayerActionException(const std::string& m) : GameDevException(m) {}
};

}  // namespace gamedev
