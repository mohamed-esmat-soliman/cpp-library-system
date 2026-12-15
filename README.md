# Library system in C++

> Starter practice project, built with help while learning object-oriented C++. Not original work.

A small command line library in C++17: it keeps books and magazines, lets members borrow and return
them, and saves everything to a text file. It was written as a practice project to work through
abstract classes, inheritance, virtual functions, smart pointers, exceptions and file I/O.

## Build and run

You need a C++17 compiler. With g++:

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o library
./library < demo.txt
```

`demo.txt` is a full scripted session, so the command above runs the whole program end to end. To
use it by hand, run `./library` and type `help`.

## Concepts it covers

- Why an abstract base class with virtual functions beats one big `struct` with a type field.
- How `std::unique_ptr` in a `std::vector` keeps different subclasses in one container without leaking.
- Splitting work into small methods (`lend`, `takeBack`, `describe`) so each rule lives in one place.
- Writing and parsing a small text format, and what breaks in it.
- Turning errors into exceptions and handling them in one place, so one bad line does not kill the session.

## How it is built

- `Item` is an abstract class with `type()`, `loanDays()` and `detail()` as pure virtual functions. `Book` (14 day loan) and `Magazine` (3 day loan) inherit from it.
- `Person` is an abstract class with `role()` and `maxItems()`. `Member` inherits from it and is limited to 3 items.
- `Library` keeps the items in a `std::vector<std::unique_ptr<Item>>`, so one container holds both kinds and the right virtual function is called for each.
- `save` and `load` use a plain text format, one record per line:
  `ITEM|Book|1|Clean Code|2008|by Robert C. Martin|1|2`
- Bad input throws `std::runtime_error` (unknown id, item already borrowed, member over the limit, wrong number of fields) and `main` catches it, so the program prints `ERROR: ...` and keeps going instead of crashing.

## Commands

- `list`
- `add book|<title>|<year>|<author>`
- `add magazine|<title>|<year>|<issue>`
- `add member|<id>|<name>`
- `borrow|<member id>|<item id>`
- `return|<item id>`
- `save|<path>` and `load|<path>`
- `quit`

Titles and names cannot contain `|`, because that is the field separator.
