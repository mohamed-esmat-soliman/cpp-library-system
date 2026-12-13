// A small library system to practise classes, inheritance, virtual functions,
// smart pointers, exceptions and file storage.
//
// Build: g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o library
// Run:   ./library < demo.txt      (or ./library and type "help")

#include <algorithm>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string current;
    std::istringstream stream(text);
    while (std::getline(stream, current, separator)) {
        parts.push_back(current);
    }
    return parts;
}

std::string trim(const std::string& text) {
    const std::string space = " \t\r\n";
    const std::size_t first = text.find_first_not_of(space);
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = text.find_last_not_of(space);
    return text.substr(first, last - first + 1);
}

void checkNoPipe(const std::string& value, const std::string& what) {
    if (value.find('|') != std::string::npos) {
        throw std::runtime_error(what + " cannot contain the | character");
    }
}

}  // namespace

// ------------------------------------------------------------------ items

class Item {
public:
    Item(int id, std::string title, int year)
        : id_(id), title_(std::move(title)), year_(year) {}
    virtual ~Item() = default;

    int id() const { return id_; }
    const std::string& title() const { return title_; }
    int year() const { return year_; }
    bool borrowed() const { return borrowed_; }
    int borrowerId() const { return borrowerId_; }

    void lend(int memberId) {
        if (borrowed_) {
            throw std::runtime_error("item #" + std::to_string(id_) + " is already borrowed");
        }
        borrowed_ = true;
        borrowerId_ = memberId;
    }

    void takeBack() {
        if (!borrowed_) {
            throw std::runtime_error("item #" + std::to_string(id_) + " is not borrowed");
        }
        borrowed_ = false;
        borrowerId_ = -1;
    }

    // Every kind of item answers these for itself.
    virtual std::string type() const = 0;
    virtual int loanDays() const = 0;
    virtual std::string detail() const = 0;

    std::string describe() const {
        std::ostringstream out;
        out << "#" << id_ << " [" << type() << "] " << title_ << " (" << year_ << ")";
        if (!detail().empty()) {
            out << ", " << detail();
        }
        out << " | " << loanDays() << " day loan | ";
        if (borrowed_) {
            out << "borrowed by member " << borrowerId_;
        } else {
            out << "available";
        }
        return out.str();
    }

private:
    int id_;
    std::string title_;
    int year_;
    bool borrowed_ = false;
    int borrowerId_ = -1;
};

class Book : public Item {
public:
    Book(int id, std::string title, int year, std::string author)
        : Item(id, std::move(title), year), author_(std::move(author)) {}

    std::string type() const override { return "Book"; }
    int loanDays() const override { return 14; }
    std::string detail() const override { return "by " + author_; }

private:
    std::string author_;
};

class Magazine : public Item {
public:
    Magazine(int id, std::string title, int year, int issue)
        : Item(id, std::move(title), year), issue_(issue) {}

    std::string type() const override { return "Magazine"; }
    int loanDays() const override { return 3; }
    std::string detail() const override { return "issue " + std::to_string(issue_); }

private:
    int issue_;
};

// ----------------------------------------------------------------- people

class Person {
public:
    Person(int id, std::string name) : id_(id), name_(std::move(name)) {}
    virtual ~Person() = default;

    int id() const { return id_; }
    const std::string& name() const { return name_; }

    virtual std::string role() const = 0;
    virtual int maxItems() const = 0;

private:
    int id_;
    std::string name_;
};

class Member : public Person {
public:
    Member(int id, std::string name) : Person(id, std::move(name)) {}

    std::string role() const override { return "member"; }
    int maxItems() const override { return 3; }
};

// ---------------------------------------------------------------- library

class Library {
public:
    int addBook(const std::string& title, int year, const std::string& author) {
        checkNoPipe(title, "title");
        checkNoPipe(author, "author");
        const int id = nextId_++;
        items_.push_back(std::make_unique<Book>(id, title, year, author));
        return id;
    }

    int addMagazine(const std::string& title, int year, int issue) {
        checkNoPipe(title, "title");
        const int id = nextId_++;
        items_.push_back(std::make_unique<Magazine>(id, title, year, issue));
        return id;
    }

    void addMember(int id, const std::string& name) {
        checkNoPipe(name, "name");
        if (findMember(id) != nullptr) {
            throw std::runtime_error("member " + std::to_string(id) + " already exists");
        }
        members_.emplace_back(id, name);
    }

    void list() const {
        if (items_.empty()) {
            std::cout << "(no items yet)\n";
        }
        for (const auto& item : items_) {
            std::cout << item->describe() << "\n";
        }
        std::cout << "-- " << items_.size() << " item(s), " << members_.size()
                  << " member(s)\n";
    }

    void lend(int memberId, int itemId) {
        Member* member = findMember(memberId);
        if (member == nullptr) {
            throw std::runtime_error("no member with id " + std::to_string(memberId));
        }
        Item* item = findItem(itemId);
        if (item == nullptr) {
            throw std::runtime_error("no item with id " + std::to_string(itemId));
        }
        const int held = borrowedCount(memberId);
        if (held >= member->maxItems()) {
            throw std::runtime_error(member->name() + " already holds " +
                                     std::to_string(held) + " item(s), the limit is " +
                                     std::to_string(member->maxItems()));
        }
        item->lend(memberId);
        std::cout << "OK: " << member->name() << " borrowed \"" << item->title()
                  << "\" for " << item->loanDays() << " days\n";
    }

    void takeBack(int itemId) {
        Item* item = findItem(itemId);
        if (item == nullptr) {
            throw std::runtime_error("no item with id " + std::to_string(itemId));
        }
        item->takeBack();
        std::cout << "OK: \"" << item->title() << "\" is back in the library\n";
    }

    void save(const std::string& path) const {
        std::ofstream out(path);
        if (!out) {
            throw std::runtime_error("cannot write " + path);
        }
        for (const auto& member : members_) {
            out << "MEMBER|" << member.id() << "|" << member.name() << "\n";
        }
        for (const auto& item : items_) {
            out << "ITEM|" << item->type() << "|" << item->id() << "|" << item->title() << "|"
                << item->year() << "|" << item->detail() << "|" << item->borrowed() << "|"
                << item->borrowerId() << "\n";
        }
        std::cout << "OK: saved " << items_.size() << " item(s) and " << members_.size()
                  << " member(s) to " << path << "\n";
    }

    void load(const std::string& path) {
        std::ifstream in(path);
        if (!in) {
            throw std::runtime_error("cannot read " + path);
        }

        std::vector<std::unique_ptr<Item>> items;
        std::vector<Member> members;
        int highestId = 0;
        std::string line;

        while (std::getline(in, line)) {
            if (trim(line).empty()) {
                continue;
            }
            const std::vector<std::string> f = split(line, '|');
            if (f[0] == "MEMBER" && f.size() == 3) {
                members.emplace_back(std::stoi(f[1]), f[2]);
            } else if (f[0] == "ITEM" && f.size() == 8) {
                const std::string& kind = f[1];
                const int id = std::stoi(f[2]);
                const std::string& title = f[3];
                const int year = std::stoi(f[4]);
                const std::string& detail = f[5];
                const bool isBorrowed = f[6] == "1";
                const int borrowerId = std::stoi(f[7]);

                std::unique_ptr<Item> item;
                if (kind == "Book") {
                    const std::string prefix = "by ";
                    std::string author = detail;
                    if (author.rfind(prefix, 0) == 0) {
                        author = author.substr(prefix.size());
                    }
                    item = std::make_unique<Book>(id, title, year, author);
                } else if (kind == "Magazine") {
                    const std::string prefix = "issue ";
                    std::string issue = detail;
                    if (issue.rfind(prefix, 0) == 0) {
                        issue = issue.substr(prefix.size());
                    }
                    item = std::make_unique<Magazine>(id, title, year, std::stoi(issue));
                } else {
                    throw std::runtime_error("unknown item kind in " + path + ": " + kind);
                }
                if (isBorrowed) {
                    item->lend(borrowerId);
                }
                highestId = std::max(highestId, id);
                items.push_back(std::move(item));
            } else {
                throw std::runtime_error("bad line in " + path + ": " + line);
            }
        }

        items_ = std::move(items);
        members_ = std::move(members);
        nextId_ = highestId + 1;
        std::cout << "OK: loaded " << items_.size() << " item(s) and " << members_.size()
                  << " member(s) from " << path << "\n";
    }

    std::size_t itemCount() const { return items_.size(); }

private:
    Item* findItem(int id) {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [id](const std::unique_ptr<Item>& item) { return item->id() == id; });
        return it == items_.end() ? nullptr : it->get();
    }

    Member* findMember(int id) {
        auto it = std::find_if(members_.begin(), members_.end(),
                               [id](const Member& member) { return member.id() == id; });
        return it == members_.end() ? nullptr : &*it;
    }

    int borrowedCount(int memberId) const {
        return static_cast<int>(std::count_if(
            items_.begin(), items_.end(), [memberId](const std::unique_ptr<Item>& item) {
                return item->borrowed() && item->borrowerId() == memberId;
            }));
    }

    std::vector<std::unique_ptr<Item>> items_;
    std::vector<Member> members_;
    int nextId_ = 1;
};

// ------------------------------------------------------------------- main

namespace {

void printHelp() {
    std::cout << "commands:\n"
                 "  list\n"
                 "  add book|<title>|<year>|<author>\n"
                 "  add magazine|<title>|<year>|<issue>\n"
                 "  add member|<id>|<name>\n"
                 "  borrow|<member id>|<item id>\n"
                 "  return|<item id>\n"
                 "  save|<path>\n"
                 "  load|<path>\n"
                 "  quit\n";
}

void needFields(const std::vector<std::string>& fields, std::size_t count) {
    if (fields.size() != count) {
        throw std::runtime_error("wrong number of fields, type help");
    }
}

}  // namespace

int main() {
    Library library;
    std::cout << "Library system. Type help for commands.\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (trim(line).empty()) {
            continue;
        }
        const std::vector<std::string> fields = split(line, '|');
        const std::string command = trim(fields[0]);

        try {
            if (command == "help") {
                printHelp();
            } else if (command == "list") {
                library.list();
            } else if (command == "add book") {
                needFields(fields, 4);
                const int id = library.addBook(fields[1], std::stoi(fields[2]), fields[3]);
                std::cout << "OK: book added with id #" << id << "\n";
            } else if (command == "add magazine") {
                needFields(fields, 4);
                const int id = library.addMagazine(fields[1], std::stoi(fields[2]),
                                                   std::stoi(fields[3]));
                std::cout << "OK: magazine added with id #" << id << "\n";
            } else if (command == "add member") {
                needFields(fields, 3);
                library.addMember(std::stoi(fields[1]), fields[2]);
                std::cout << "OK: member " << fields[1] << " added\n";
            } else if (command == "borrow") {
                needFields(fields, 3);
                library.lend(std::stoi(fields[1]), std::stoi(fields[2]));
            } else if (command == "return") {
                needFields(fields, 2);
                library.takeBack(std::stoi(fields[1]));
            } else if (command == "save") {
                needFields(fields, 2);
                library.save(fields[1]);
            } else if (command == "load") {
                needFields(fields, 2);
                library.load(fields[1]);
            } else if (command == "quit" || command == "exit") {
                break;
            } else {
                std::cout << "unknown command: " << command << " (type help)\n";
            }
        } catch (const std::exception& error) {
            std::cout << "ERROR: " << error.what() << "\n";
        }
    }

    std::cout << "bye\n";
    return 0;
}
