#include "library.h"

#include <fstream>
#include <iostream>
#include <algorithm>

// ---------------- ENUM HELPERS ----------------

std::string memberTypeToString(MemberType t) {
    switch (t) {
        case MemberType::Student: return "Student";
        case MemberType::Teacher: return "Teacher";
        case MemberType::Admin:   return "Admin";
    }
    return "Student";
}

MemberType memberTypeFromString(const std::string& s) {
    if (s == "Teacher") return MemberType::Teacher;
    if (s == "Admin")   return MemberType::Admin;
    return MemberType::Student;
}

std::string statusToString(MemberStatus status) {
    switch (status) {
        case MemberStatus::Active:      return "Active";
        case MemberStatus::Inactive:    return "Inactive";
        case MemberStatus::Suspended:   return "Suspended";
        case MemberStatus::Blacklisted: return "Blacklisted";
    }
    return "Active";
}

MemberStatus statusFromString(const std::string& s) {
    if (s == "Inactive")    return MemberStatus::Inactive;
    if (s == "Suspended")   return MemberStatus::Suspended;
    if (s == "Blacklisted") return MemberStatus::Blacklisted;
    return MemberStatus::Active;
}

// ---------------- BOOK IMPLEMENTATION ----------------

Book::Book() : id(0), title(""), author(""), isAvailable(true) {}

Book::Book(int _id, const std::string& _title, const std::string& _author)
    : id(_id), title(_title), author(_author), isAvailable(true) {}

int Book::getId() const { return id; }
std::string Book::getTitle() const { return title; }
std::string Book::getAuthor() const { return author; }
bool Book::available() const { return isAvailable; }

void Book::setAvailable(bool b) { isAvailable = b; }

void to_json(json& j, const Book& b) {
    j = json{
        {"id", b.id},
        {"title", b.title},
        {"author", b.author},
        {"isAvailable", b.isAvailable}
    };
}

void from_json(const json& j, Book& b) {
    j.at("id").get_to(b.id);
    j.at("title").get_to(b.title);
    j.at("author").get_to(b.author);
    j.at("isAvailable").get_to(b.isAvailable);
}

// ---------------- MEMBER BASE IMPLEMENTATION ----------------

Member::Member(int _id, const std::string& _name,
               const std::vector<int>& borrowed,
               MemberStatus _status)
    : id(_id), name(_name), borrowedBooks(borrowed), status(_status) {}

int Member::getId() const { return id; }
std::string Member::getName() const { return name; }
const std::vector<int>& Member::getBorrowedBooks() const { return borrowedBooks; }

MemberStatus Member::getStatus() const {
    return status;
}

void Member::setStatus(MemberStatus s) {
    status = s;
}

void Member::borrowBook(int bookId) {
    borrowedBooks.push_back(bookId);
}

void Member::returnBook(int bookId) {
    borrowedBooks.erase(
        std::remove(borrowedBooks.begin(), borrowedBooks.end(), bookId),
        borrowedBooks.end()
    );
}

json Member::toJson() const {
    json j;
    j["id"] = id;
    j["name"] = name;
    j["type"] = memberTypeToString(getType());
    j["borrowedBooks"] = borrowedBooks;
    j["status"] = statusToString(status);
    return j;
}

std::unique_ptr<Member> Member::fromJson(const json& j) {
    int id;
    std::string name;
    std::vector<int> borrowed;
    std::string typeStr;
    std::string statusStr = "Active";

    j.at("id").get_to(id);
    j.at("name").get_to(name);
    j.at("type").get_to(typeStr);

    if (j.contains("borrowedBooks")) {
        j.at("borrowedBooks").get_to(borrowed);
    }

    if (j.contains("status")) {
        j.at("status").get_to(statusStr);
    }

    MemberType t = memberTypeFromString(typeStr);
    MemberStatus st = statusFromString(statusStr);

    switch (t) {
        case MemberType::Student:
            return std::make_unique<Student>(id, name, borrowed, st);
        case MemberType::Teacher:
            return std::make_unique<Teacher>(id, name, borrowed, st);
        case MemberType::Admin:
            return std::make_unique<Admin>(id, name, borrowed, st);
    }

    // fallback (should not really reach here)
    return std::make_unique<Student>(id, name, borrowed, st);
}

// ---------------- DERIVED CLASSES IMPLEMENTATION ----------------

Student::Student(int id, const std::string& name,
                 const std::vector<int>& borrowed,
                 MemberStatus status)
    : Member(id, name, borrowed, status) {}

MemberType Student::getType() const {
    return MemberType::Student;
}

Teacher::Teacher(int id, const std::string& name,
                 const std::vector<int>& borrowed,
                 MemberStatus status)
    : Member(id, name, borrowed, status) {}

MemberType Teacher::getType() const {
    return MemberType::Teacher;
}

Admin::Admin(int id, const std::string& name,
             const std::vector<int>& borrowed,
             MemberStatus status)
    : Member(id, name, borrowed, status) {}

MemberType Admin::getType() const {
    return MemberType::Admin;
}

// ---------------- LIBRARY IMPLEMENTATION ----------------

Library::Library(const std::string& booksFile,
                 const std::string& membersFile)
    : booksFilePath(booksFile),
      membersFilePath(membersFile),
      nextBookId(1),
      nextMemberId(1) {}

// Load from JSON files
void Library::load() {
    // --------- Load books ----------
    {
        std::ifstream in(booksFilePath);
        if (in) {
            json j;
            in >> j;
            books = j.get<std::vector<Book>>();
            for (const auto& b : books) {
                nextBookId = std::max(nextBookId, b.getId() + 1);
            }
        }
    }

    // --------- Load members ----------
    {
        std::ifstream in(membersFilePath);
        members.clear();

        bool hasAdmin = false;

        if (in) {
            json j;
            in >> j;

            if (j.is_array()) {
                for (const auto& item : j) {
                    auto ptr = Member::fromJson(item);
                    if (ptr) {
                        if (ptr->getType() == MemberType::Admin) {
                            hasAdmin = true;
                        }
                        nextMemberId = std::max(nextMemberId, ptr->getId() + 1);
                        members.push_back(std::move(ptr));
                    }
                }
            }
        }

        // Agar koi Admin nahi mila, to default admin bana do
        if (!hasAdmin) {
            int id = nextMemberId++;
            members.push_back(std::make_unique<Admin>(id, "SuperAdmin"));
            std::cout << "No admin found. Created default Admin with ID "
                      << id << " (SuperAdmin).\n";
        }
    }
}

bool Library::isAdmin(int memberId) const {
    for (const auto& m : members) {
        if (m->getId() == memberId) {
            return m->getType() == MemberType::Admin;
        }
    }
    return false;
}

// Save to JSON files
void Library::save() const {
    {
        std::ofstream out(booksFilePath);
        if (!out) {
            std::cerr << "Error: cannot open " << booksFilePath << " for writing.\n";
        } else {
            json j = books;
            out << j.dump(4);
        }
    }

    {
        std::ofstream out(membersFilePath);
        if (!out) {
            std::cerr << "Error: cannot open " << membersFilePath << " for writing.\n";
        } else {
            json jMembers = json::array();
            for (const auto& m : members) {
                jMembers.push_back(m->toJson());
            }
            out << jMembers.dump(4);
        }
    }
}

// ----------- Book operations -----------

bool Library::addBook(const std::string& title,
                      const std::string& author,
                      int adminId) {
    if (!isAdmin(adminId)) {
        std::cout << "Permission denied: only Admin can add books.\n";
        return false;
    }

    books.emplace_back(nextBookId++, title, author);
    std::cout << "Book added successfully.\n";
    return true;
}

void Library::listBooks() const {
    if (books.empty()) {
        std::cout << "No books in the library.\n";
        return;
    }

    for (const auto& b : books) {
        std::cout << "ID: " << b.getId()
                  << " | Title: " << b.getTitle()
                  << " | Author: " << b.getAuthor()
                  << " | " << (b.available() ? "Available" : "Borrowed")
                  << "\n";
    }
}

Book* Library::findBook(int id) {
    for (auto& b : books) {
        if (b.getId() == id) return &b;
    }
    return nullptr;
}

Member* Library::findMember(int id) {
    for (auto& m : members) {
        if (m->getId() == id) return m.get();
    }
    return nullptr;
}

bool Library::borrowBook(int bookId, int memberId) {
    Book* b = findBook(bookId);
    Member* m = findMember(memberId);

    if (!b) {
        std::cout << "Book not found.\n";
        return false;
    }
    if (!m) {
        std::cout << "Member not found.\n";
        return false;
    }

    if (m->getStatus() != MemberStatus::Active) {
        std::cout << "This member is not allowed to borrow books (status: "
                  << statusToString(m->getStatus()) << ").\n";
        return false;
    }

    if (!b->available()) {
        std::cout << "Book already borrowed.\n";
        return false;
    }

    b->setAvailable(false);
    m->borrowBook(bookId);
    std::cout << "Book borrowed successfully.\n";
    return true;
}

bool Library::returnBook(int bookId, int memberId) {
    Book* b = findBook(bookId);
    Member* m = findMember(memberId);

    if (!b) {
        std::cout << "Book not found.\n";
        return false;
    }
    if (!m) {
        std::cout << "Member not found.\n";
        return false;
    }

    m->returnBook(bookId);
    b->setAvailable(true);
    std::cout << "Book returned successfully.\n";
    return true;
}

// ----------- Member operations -----------

bool Library::addMember(const std::string& name, MemberType type, int adminId) {
    if (!isAdmin(adminId)) {
        std::cout << "Permission denied: only Admin can add members.\n";
        return false;
    }

    int id = nextMemberId++;

    switch (type) {
        case MemberType::Student:
            members.push_back(std::make_unique<Student>(id, name));
            break;
        case MemberType::Teacher:
            members.push_back(std::make_unique<Teacher>(id, name));
            break;
        case MemberType::Admin:
            members.push_back(std::make_unique<Admin>(id, name));
            break;
    }

    std::cout << "Member added with ID: " << id
              << " (" << memberTypeToString(type) << ")\n";
    return true;
}

void Library::listMembers() const {
    if (members.empty()) {
        std::cout << "No members in the system.\n";
        return;
    }

    for (const auto& m : members) {
        std::cout << "ID: " << m->getId()
                  << " | Name: " << m->getName()
                  << " | Type: " << memberTypeToString(m->getType())
                  << " | Status: " << statusToString(m->getStatus())
                  << " | Borrowed: ";

        const auto& bor = m->getBorrowedBooks();
        if (bor.empty()) {
            std::cout << "None";
        } else {
            for (int id : bor) std::cout << id << " ";
        }
        std::cout << "\n";
    }
}