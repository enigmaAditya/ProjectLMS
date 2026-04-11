#include "library.h"

#include <fstream>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <vector>

// ---------------- CONFIG CONSTANTS ----------------

// Book count limits per member type
static constexpr int MAX_STUDENT_BOOKS = 3;
static constexpr int MAX_TEACHER_BOOKS = 5;
static constexpr int MAX_ADMIN_BOOKS   = 1000; // practically unlimited

// Borrowing days per member type
static constexpr int DAYS_STUDENT = 7;
static constexpr int DAYS_TEACHER = 14;
static constexpr int DAYS_ADMIN   = 30;

// ---- Helper: lowercase ----
static std::string toLower(const std::string& s) {
    std::string temp = s;
    std::transform(temp.begin(), temp.end(), temp.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return temp;
}

// Helper functions (limits / days)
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

// ---- Date helpers (YYYY-MM-DD) ----
static std::string formatDate(std::chrono::system_clock::time_point tp) {
    using namespace std;

    std::time_t tt = std::chrono::system_clock::to_time_t(tp);
    std::tm local{};

#if defined(_MSC_VER)
    localtime_s(&local, &tt);        // MSVC
#else
    local = *std::localtime(&tt);    // GCC/MinGW etc.
#endif

    std::ostringstream oss;
    oss << std::put_time(&local, "%Y-%m-%d");
    return oss.str();
}

static std::string todayDate() {
    return formatDate(std::chrono::system_clock::now());
}

static std::string dateAfterDays(int d) {
    auto tp = std::chrono::system_clock::now() + std::chrono::hours(24 * d);
    return formatDate(tp);
}

// Return number of days from today until the given date (YYYY-MM-DD).
// >0  => days left
//  0  => due today
// <0  => overdue by -value days
static int daysUntil(const std::string& dueDateStr) {
    if (dueDateStr.empty()) return 0;

    std::tm tmDue{};
    std::istringstream issDue(dueDateStr);
    issDue >> std::get_time(&tmDue, "%Y-%m-%d");
    if (!issDue) {
        return 0;
    }

    std::string todayStr = todayDate();
    std::tm tmToday{};
    std::istringstream issToday(todayStr);
    issToday >> std::get_time(&tmToday, "%Y-%m-%d");
    if (!issToday) {
        return 0;
    }

    std::time_t dueT   = std::mktime(&tmDue);
    std::time_t todayT = std::mktime(&tmToday);

    double diffSec = std::difftime(dueT, todayT);
    int days = static_cast<int>(diffSec / (60 * 60 * 24));
    return days;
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

std::string categoryToString(BookCategory c) {
    switch (c) {
        case BookCategory::Programming: return "Programming";
        case BookCategory::DSA:         return "DSA";
        case BookCategory::Science:     return "Science";
        case BookCategory::Fiction:     return "Fiction";
        case BookCategory::NonFiction:  return "NonFiction";
        case BookCategory::History:     return "History";
        case BookCategory::Other:       return "Other";
    }
    return "Other";
}

BookCategory categoryFromString(const std::string& s) {
    std::string t = toLower(s);
    if (t == "programming")        return BookCategory::Programming;
    if (t == "dsa")                return BookCategory::DSA;
    if (t == "science")            return BookCategory::Science;
    if (t == "fiction")            return BookCategory::Fiction;
    if (t == "nonfiction" || t == "non-fiction")
        return BookCategory::NonFiction;
    if (t == "history")            return BookCategory::History;
    return BookCategory::Other;
}


// ---------------- BOOK IMPLEMENTATION ----------------

Book::Book()
    : id(0), title(""), author(""), isAvailable(true),
      loanDays(0), borrowDate(""), dueDate(""),
      category(BookCategory::Other) {}

Book::Book(int _id, const std::string& _title, const std::string& _author)
    : id(_id), title(_title), author(_author),
      isAvailable(true), loanDays(0),
      borrowDate(""), dueDate(""),
      category(BookCategory::Other) {}


int Book::getId() const { return id; }
std::string Book::getTitle() const { return title; }
std::string Book::getAuthor() const { return author; }
bool Book::available() const { return isAvailable; }
int Book::getLoanDays() const { return loanDays; }
std::string Book::getBorrowDate() const { return borrowDate; }
std::string Book::getDueDate() const { return dueDate; }
BookCategory Book::getCategory() const { return category; }

void Book::setAvailable(bool b) { isAvailable = b; }
void Book::setLoanDays(int days) { loanDays = days; }
void Book::setBorrowDate(const std::string& d) { borrowDate = d; }
void Book::setDueDate(const std::string& d) { dueDate = d; }
void Book::setCategory(BookCategory c) { category = c; }

void to_json(json& j, const Book& b) {
    j = json{
        {"id", b.id},
        {"title", b.title},
        {"author", b.author},
        {"isAvailable", b.isAvailable},
        {"loanDays", b.loanDays},
        {"borrowDate", b.borrowDate},
        {"dueDate", b.dueDate},
        {"category", categoryToString(b.category)}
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

    if (j.contains("borrowDate")) {
        j.at("borrowDate").get_to(b.borrowDate);
    } else {
        b.borrowDate = "";
    }

    if (j.contains("dueDate")) {
        j.at("dueDate").get_to(b.dueDate);
    } else {
        b.dueDate = "";
    }

    if (j.contains("category")) {
        std::string catStr;
        j.at("category").get_to(catStr);
        b.category = categoryFromString(catStr);
    } else {
        b.category = BookCategory::Other;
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
                 const std::string& membersFile,
                 const std::string& configFile)
    : booksFilePath(booksFile),
      membersFilePath(membersFile),
      configFilePath(configFile),
      nextBookId(1),
      nextMemberId(1),
      nextStudentId(2000),
      nextTeacherId(3000),
      nextAdminId(1000) {}

// Load from JSON files
void Library::load() {
    // 1. Load Config if exists
    {
        std::ifstream in(configFilePath);
        if (in) {
            json j;
            in >> j;
            if (j.contains("nextBookId")) j.at("nextBookId").get_to(nextBookId);
            if (j.contains("nextMemberId")) j.at("nextMemberId").get_to(nextMemberId);
            if (j.contains("nextStudentId")) j.at("nextStudentId").get_to(nextStudentId);
            if (j.contains("nextTeacherId")) j.at("nextTeacherId").get_to(nextTeacherId);
            if (j.contains("nextAdminId")) j.at("nextAdminId").get_to(nextAdminId);
        }
    }

    // 2. Load Books (graceful)
    {
        std::ifstream in(booksFilePath);
        if (!in) {
            // Create empty file if not exists
            std::ofstream out(booksFilePath);
            out << "[]";
            out.close();
            books = {};
        } else {
            json j;
            try {
                in >> j;
                books = j.get<std::vector<Book>>();
                // Sync nextBookId if file has higher IDs (safety check)
                for (const auto& b : books) {
                    nextBookId = std::max(nextBookId, b.getId() + 1);
                }
            } catch (...) {
                std::cerr << "Warning: Failed to parse books.json. Starting with empty library.\n";
                books = {};
            }
        }
    }

    // 3. Load Members (graceful)
    {
        std::ifstream in(membersFilePath);
         if (!in) {
            // Create empty file if not exists
            std::ofstream out(membersFilePath);
            out << "[]";
            out.close();
        } 
        
        // Re-open in read mode
        std::ifstream in2(membersFilePath);
        members.clear();
        bool hasAdmin = false;
        
        // We track max found IDs to ensure we don't overlap even if config was lost
        int maxStudentId = nextStudentId;
        int maxTeacherId = nextTeacherId;
        int maxAdminId   = nextAdminId;
        int maxMemId     = nextMemberId;

        if (in2) {
            json j;
            try {
                in2 >> j;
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
                            maxMemId = std::max(maxMemId, id + 1);
                            members.push_back(std::move(ptr));
                        }
                    }
                }
            } catch (...) {
                 std::cerr << "Warning: Failed to parse members.json. starting with empty member list.\n";
            }
        }
        
        // Update counters to be at least what we found (safety net)
        nextStudentId = std::max(nextStudentId, maxStudentId);
        nextTeacherId = std::max(nextTeacherId, maxTeacherId);
        nextAdminId   = std::max(nextAdminId, maxAdminId);
        nextMemberId  = std::max(nextMemberId, maxMemId);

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
    // 1. Save Config
    {
        std::ofstream out(configFilePath);
        if (out) {
            json j;
            j["nextBookId"] = nextBookId;
            j["nextMemberId"] = nextMemberId;
            j["nextStudentId"] = nextStudentId;
            j["nextTeacherId"] = nextTeacherId;
            j["nextAdminId"] = nextAdminId;
            out << j.dump(4);
        }
    }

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
                      BookCategory category,
                      int adminId) {
    if (!isAdmin(adminId)) {
        std::cout << "Permission denied: only Admin can add books.\n";
        return false;
    }

    books.emplace_back(nextBookId++, title, author);
    books.back().setCategory(category);

    std::cout << "Book added successfully in category: "
              << categoryToString(category) << ".\n";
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
                  << " | Category: " << categoryToString(b.getCategory())
                  << " | ";

        if (b.available()) {
            std::cout << "Available";
        } else {
            std::cout << "Borrowed"
                      << " | Loan days: " << b.getLoanDays()
                      << " | Borrowed on: " << b.getBorrowDate()
                      << " | Due: " << b.getDueDate();

            int daysLeft = daysUntil(b.getDueDate());
            if (daysLeft > 0) {
                std::cout << " (" << daysLeft << " days left)";
            } else if (daysLeft == 0) {
                std::cout << " (due today)";
            } else { // overdue
                std::cout << " (OVERDUE by " << -daysLeft << " days)";
            }
        }
        std::cout << "\n";
    }
}
static int levenshtein(const std::string& a, const std::string& b) {
    const size_t n = a.size();
    const size_t m = b.size();
    if (n == 0) return static_cast<int>(m);
    if (m == 0) return static_cast<int>(n);

    std::vector<int> prev(m + 1), curr(m + 1);

    for (size_t j = 0; j <= m; ++j) {
        prev[j] = static_cast<int>(j);
    }

    for (size_t i = 0; i < n; ++i) {
        curr[0] = static_cast<int>(i + 1);
        for (size_t j = 0; j < m; ++j) {
            int cost = (a[i] == b[j]) ? 0 : 1;
            curr[j + 1] = std::min({
                curr[j] + 1,        // insertion
                prev[j + 1] + 1,    // deletion
                prev[j] + cost      // substitution
            });
        }
        prev.swap(curr);
    }
    return prev[m];
}

std::vector<Book*> Library::searchBooksByTitle(const std::string& title) {
    std::vector<Book*> results;
    std::string key = toLower(title);

    for (auto& b : books) {
        if (toLower(b.getTitle()).find(key) != std::string::npos) {
            results.push_back(&b);
        }
    }
    return results;
}

std::vector<Book*> Library::searchBooksByAuthor(const std::string& author) {
    std::vector<Book*> results;
    std::string key = toLower(author);

    for (auto& b : books) {
        if (toLower(b.getAuthor()).find(key) != std::string::npos) {
            results.push_back(&b);
        }
    }
    return results;
}

Book* Library::searchBookById(int id) {
    return findBook(id);
}

std::vector<Book*> Library::filterBooksByCategory(BookCategory category) {
    std::vector<Book*> results;
    for (auto& b : books) {
        if (b.getCategory() == category) {
            results.push_back(&b);
        }
    }
    return results;
}

std::vector<Book*> Library::suggestBooks(const std::string& query) {
    std::vector<std::pair<int, Book*>> scored;
    std::string key = toLower(query);

    for (auto& b : books) {
        std::string t = toLower(b.getTitle());
        std::string a = toLower(b.getAuthor());

        int distTitle  = levenshtein(key, t);
        int distAuthor = levenshtein(key, a);
        int best = std::min(distTitle, distAuthor);

        scored.push_back({ best, &b });
    }

    // sort by distance (smaller = more similar)
    std::sort(scored.begin(), scored.end(),
              [](const auto& p1, const auto& p2) {
                  return p1.first < p2.first;
              });

    std::vector<Book*> suggestions;
    // pick top few with reasonable distance
    for (const auto& p : scored) {
        if (p.first > 5) break; // threshold, tweakable
        suggestions.push_back(p.second);
        if (suggestions.size() == 3) break; // top 3
    }

    return suggestions;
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

    // 🔹 Overdue check: member ke paas koi overdue book hai?
    bool hasOverdue = false;
    for (int borrowedId : m->getBorrowedBooks()) {
        Book* bb = findBook(borrowedId);
        if (!bb) continue;

        // sirf borrowed hi consider karo
        if (!bb->available()) {
            int left = daysUntil(bb->getDueDate());
            if (left < 0) {
                hasOverdue = true;
                break;
            }
        }
    }
    if (hasOverdue) {
        std::cout << "This member has overdue books. "
                  << "Return overdue books before borrowing new ones.\n";
        return false;
    }

    // 🔹 Already has this same book?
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
    b->setBorrowDate(todayDate());
    b->setDueDate(dateAfterDays(days));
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
    b->setBorrowDate("");
    b->setDueDate("");

    std::cout << "Book returned successfully.\n";
    return true;
}

bool Library::renewBook(int bookId, int memberId) {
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
        std::cout << "This member is not allowed to renew books (status: "
                  << statusToString(m->getStatus()) << ").\n";
        return false;
    }

    if (b->available()) {
        std::cout << "This book is not currently borrowed, so it cannot be renewed.\n";
        return false;
    }

    // Did this member actually borrow this book?
    const auto& bor = m->getBorrowedBooks();
    if (std::find(bor.begin(), bor.end(), bookId) == bor.end()) {
        std::cout << "This member has not borrowed this book, so cannot renew it.\n";
        return false;
    }

    // Overdue books cannot be renewed
    int left = daysUntil(b->getDueDate());
    if (left < 0) {
        std::cout << "This book is already overdue by " << -left
                  << " days. Please return it instead of renewing.\n";
        return false;
    }

    // Extend due date by the member's normal loan period from TODAY
    int extraDays = getBorrowDays(m->getType());
    b->setDueDate(dateAfterDays(extraDays));

    std::cout << "Book renewed successfully. New due date: "
              << b->getDueDate() << " (" << extraDays << " more days).\n";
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

std::vector<Member*> Library::searchMembersByName(const std::string& name) {
    std::vector<Member*> results;
    std::string key = toLower(name);

    for (auto& m : members) {
        if (toLower(m->getName()).find(key) != std::string::npos) {
            results.push_back(m.get());
        }
    }
    return results;
}

Member* Library::searchMemberById(int id) {
    return findMember(id);
}

std::vector<Member*> Library::filterMembersByType(MemberType type) {
    std::vector<Member*> results;
    for (auto& m : members) {
        if (m->getType() == type) {
            results.push_back(m.get());
        }
    }
    return results;
}