#include "library.h"

#include <fstream>
#include <iostream>
#include <algorithm>

// ---------------- CONFIG CONSTANTS ----------------

// Book count limits per member type
static constexpr int MAX_STUDENT_BOOKS = 3;
static constexpr int MAX_TEACHER_BOOKS = 5;
static constexpr int MAX_ADMIN_BOOKS   = 1000; // practically unlimited

// Borrowing days per member type
static constexpr int DAYS_STUDENT = 7;
static constexpr int DAYS_TEACHER = 14;
static constexpr int DAYS_ADMIN   = 30;

// Helper functions
static int getBorrowLimit(MemberType t) {
    switch (t) {
        case MemberType::Student: return MAX_STUDENT_BOOKS;
        case MemberType::Teacher: return MAX_TEACHER_BOOKS;
        case MemberType::Admin:   return MAX_ADMIN_BOOKS;
    }
    return MAX_STUDENT_BOOKS;
}

static int getBorrowDays(MemberType t) {
    switch (t) {
        case MemberType::Student: return DAYS_STUDENT;
        case MemberType::Teacher: return DAYS_TEACHER;
        case MemberType::Admin:   return DAYS_ADMIN;
    }
    return DAYS_STUDENT;
}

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

Book::Book() : id(0), title(""), author(""), isAvailable(true), loanDays(0) {}

Book::Book(int _id, const std::string& _title, const std::string& _author)
    : id(_id), title(_title), author(_author), isAvailable(true), loanDays(0) {}

int Book::getId() const { return id; }
std::string Book::getTitle() const { return title; }
std::string Book::getAuthor() const { return author; }
bool Book::available() const { return isAvailable; }
int Book::getLoanDays() const { return loanDays; }

void Book::setAvailable(bool b) { isAvailable = b; }
void Book::setLoanDays(int days) { loanDays = days; }

void to_json(json& j, const Book& b) {
    j = json{
        {"id", b.id},
        {"title", b.title},
        {"author", b.author},
        {"isAvailable", b.isAvailable},
        {"loanDays", b.loanDays}
    };
}

void from_json(const json& j, Book& b) {
    j.at("id").get_to(b.id);
    j.at("title").get_to(b.title);
    j.at("author").get_to(b.author);
    j.at("isAvailable").get_to(b.isAvailable);
    if (j.contains("loanDays")) {
        j.at("loanDays").get_to(b.loanDays);
    } else {
        b.loanDays = 0;
    }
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
      nextMemberId(1),
      nextStudentId(2000),
      nextTeacherId(3000),
      nextAdminId(1000) {}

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
        int maxStudentId = nextStudentId;
        int maxTeacherId = nextTeacherId;
        int maxAdminId   = nextAdminId;

        if (in) {
            json j;
            in >> j;

            if (j.is_array()) {
                for (const auto& item : j) {
                    auto ptr = Member::fromJson(item);
                    if (ptr) {
                        MemberType t = ptr->getType();
                        int id = ptr->getId();

                        if (t == MemberType::Admin) {
                            hasAdmin = true;
                            maxAdminId = std::max(maxAdminId, id + 1);
                        } else if (t == MemberType::Student) {
                            maxStudentId = std::max(maxStudentId, id + 1);
                        } else if (t == MemberType::Teacher) {
                            maxTeacherId = std::max(maxTeacherId, id + 1);
                        }

                        nextMemberId = std::max(nextMemberId, id + 1);
                        members.push_back(std::move(ptr));
                    }
                }
            }
        }

        nextStudentId = maxStudentId;
        nextTeacherId = maxTeacherId;
        nextAdminId   = maxAdminId;

        // Agar koi Admin nahi mila, to default admin bana do
        if (!hasAdmin) {
            int id = nextAdminId++;
            nextMemberId = std::max(nextMemberId, id + 1);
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
                  << " | " << (b.available() ? "Available" : "Borrowed");
        if (!b.available()) {
            std::cout << " | Loan days: " << b.getLoanDays();
        }
        std::cout << "\n";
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

    // 🔹 Already borrowed this same book?
    const auto& bor = m->getBorrowedBooks();
    if (std::find(bor.begin(), bor.end(), bookId) != bor.end()) {
        std::cout << "This member has already borrowed this book.\n";
        return false;
    }

    // 🔹 Book count limit check
    int currentBorrowed = static_cast<int>(bor.size());
    int limit = getBorrowLimit(m->getType());
    if (currentBorrowed >= limit) {
        std::cout << "Borrowing limit reached for this member type. "
                  << "Limit = " << limit << " books.\n";
        return false;
    }

    if (!b->available()) {
        std::cout << "Book already borrowed.\n";
        return false;
    }

    int days = getBorrowDays(m->getType());
    b->setAvailable(false);
    b->setLoanDays(days);
    m->borrowBook(bookId);

    std::cout << "Book borrowed successfully for up to "
              << days << " days.\n";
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

    const auto& bor = m->getBorrowedBooks();
    if (std::find(bor.begin(), bor.end(), bookId) == bor.end()) {
        std::cout << "This member has not borrowed this book.\n";
        return false;
    }

    m->returnBook(bookId);
    b->setAvailable(true);
    b->setLoanDays(0);

    std::cout << "Book returned successfully.\n";
    return true;
}

// ----------- Member operations -----------

bool Library::addMember(const std::string& name, MemberType type, int adminId) {
    if (!isAdmin(adminId)) {
        std::cout << "Permission denied: only Admin can add members.\n";
        return false;
    }

    int id = 0;

    switch (type) {
        case MemberType::Student:
            id = nextStudentId++;
            members.push_back(std::make_unique<Student>(id, name));
            break;
        case MemberType::Teacher:
            id = nextTeacherId++;
            members.push_back(std::make_unique<Teacher>(id, name));
            break;
        case MemberType::Admin:
            id = nextAdminId++;
            members.push_back(std::make_unique<Admin>(id, name));
            break;
    }

    nextMemberId = std::max(nextMemberId, id + 1);

    std::cout << "Member added with ID: " << id
              << " (" << memberTypeToString(type) << ")\n";
    return true;
}

bool Library::changeMemberStatus(int memberId, MemberStatus newStatus, int adminId) {
    if (!isAdmin(adminId)) {
        std::cout << "Permission denied: only Admin can change member status.\n";
        return false;
    }

    Member* m = findMember(memberId);
    if (!m) {
        std::cout << "Member not found.\n";
        return false;
    }

    m->setStatus(newStatus);

    std::cout << "Member ID " << memberId
              << " status updated to "
              << statusToString(newStatus) << ".\n";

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