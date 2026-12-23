#pragma once

#include <iosfwd>

namespace lab4::cli {

// Главное меню лабораторной работы. Ввод/вывод передаются параметрами,
// чтобы меню можно было тестировать. Возвращает 0 при нормальном выходе
// (в том числе при конце ввода).
int run(std::istream& in, std::ostream& out);

}  // namespace lab4::cli
