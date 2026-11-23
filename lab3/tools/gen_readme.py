#!/usr/bin/env python3
"""Считает статистику по include/gamedev/*.hpp и генерирует README.md.

Запуск из корня проекта:  python3 tools/gen_readme.py > README.md
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADERS = ["common", "people", "assets", "tasks", "devops", "gameplay", "business"]
MODULE_TITLES = {
    "common": "Общие типы",
    "people": "Персонал студии",
    "assets": "Игровые ассеты",
    "tasks": "Планирование и контроль качества",
    "devops": "Репозиторий, сборка, релиз",
    "gameplay": "Игровой мир и геймплей",
    "business": "Бизнес и издание",
}

CLASS_RE = re.compile(r"^(?:// Описание: (?P<desc>[^\n]*)\n)?class (?P<name>\w+)(?: : public (?P<base>[\w:]+))? \{\n(?P<body>.*?)^\};", re.S | re.M)
FIELD_RE = re.compile(r"^    [\w:<>,\s\*&]+?\s\*?&?(\w+_)(?:\{[^}]*\})?;\s*$")
METHOD_RE = re.compile(r"^    (?:static |virtual )?(?:[\w:<>,&\*]+\s+)+?(\*?&?\w+)\(.*$")
GETTER_RE = re.compile(r"\{\s*return\s+[\w_\.>\-\(\)]*?_?;?\s*\}\s*$")


def parse():
    classes = {}
    for mod in HEADERS + ["exceptions"]:
        text = (ROOT / "include" / "gamedev" / f"{mod}.hpp").read_text(encoding="utf-8")
        for m in CLASS_RE.finditer(text):
            classes[m["name"]] = {
                "module": mod,
                "desc": m["desc"] or "",
                "base": m["base"],
                "body": m["body"],
                "text": text,
            }
    return classes


def analyse(name, info):
    fields = 0
    methods = 0
    behaviours = 0
    for line in info["body"].split("\n"):
        if re.match(r"^    \w", line) is None:
            continue
        if line.strip() in ("public:", "private:", "protected:"):
            continue
        if FIELD_RE.match(line) and "(" not in line:
            fields += 1
            continue
        mm = METHOD_RE.match(line)
        if not mm:
            continue
        mname = mm.group(1).lstrip("*&")
        if mname == name or mname.startswith("~"):
            continue
        # Конструкторы с explicit/inline и т.п. уже отфильтрованы по имени.
        methods += 1
        simple = re.search(r"\{\s*return\s+[^;{}]*;\s*\}\s*$", line) and line.count("(") <= 3 and not any(
            op in line for op in ("+", "*", "/", "<", ">=", "==", "&&", "||", "?")
        )
        if not simple:
            behaviours += 1
    return fields, methods, behaviours


def main():
    classes = parse()
    exc_names = [n for n, i in classes.items() if i["module"] == "exceptions"]
    domain = {n: i for n, i in classes.items() if i["module"] != "exceptions"}

    rows = []
    total_fields = total_methods = total_behaviours = total_assoc = 0
    for mod in HEADERS:
        for name, info in domain.items():
            if info["module"] != mod:
                continue
            f, m, b = analyse(name, info)
            assoc = sorted(
                other
                for other in domain
                if other != name and re.search(r"\b" + other + r"\b", info["body"])
            )
            if info["base"] and info["base"] not in assoc and info["base"] in domain:
                assoc.append(info["base"])
            total_fields += f
            total_methods += m
            total_behaviours += b
            total_assoc += len(assoc)
            rows.append((mod, name, f, m, b, assoc, info["desc"], info["base"]))

    print("# Лабораторная работа №3. Предметная область: «Разработка игр»\n")
    print("Объектная модель игровой студии на C++17: команда, планирование, ассеты, сборка и релиз, "
          "сама игра (бой, квесты, инвентарь, магазин, сессия) и продажи. "
          "Сборка: `mkdir build && cd build && cmake .. && make`, затем `./unit_tests` и `./demo`.\n")
    print("Формат строки: `Класс | число полей | число методов | связанные классы`.\n")
    print("| Класс | Поля | Методы | Ассоциации (связанные классы) |")
    print("| ----- | ---- | ------ | ----------------------------- |")
    for r in sorted(rows, key=lambda r: r[1].lower()):
        _, name, f, m, b, assoc, desc, base = r
        print(f"| {name} | {f} | {b} | {', '.join(assoc) if assoc else '—'} |")
    print()
    print(f"### Исключения ({len(exc_names)})\n")
    for n in exc_names:
        print(f"- {n}")
    print()
    print("### Итоговая статистика\n")
    print("| Показатель | Значение |")
    print("| ---------- | -------- |")
    print(f"| Классы | {len(domain)} |")
    print(f"| Поля | {total_fields} |")
    print(f"| Поведения | {total_behaviours} |")
    print(f"| Ассоциации | {total_assoc} |")
    print(f"| Исключения | {len(exc_names)} |")


if __name__ == "__main__":
    sys.exit(main())
