#pragma once

#include <string>
#include <vector>
#include <memory>
#include "json.hpp"

using nlohmann::json;

// ---------------- ENUM ----------------

enum class MemberType {
    Student,
    Teacher,
    Admin
};

enum class MemberStatus {
    Active,
    Inactive,
    Suspended,
    Blacklisted
};

std::string memberTypeToString(MemberType type);
MemberType memberTypeFromString(const std::string& s);

std::string statusToString(MemberStatus status);
MemberStatus statusFromString(const std::string& s);

// ---------------- BOOK CLASS ----------------

class Book {
private:
    int id;
    std::string title;
    std::string author;
    bool isAvailable;
    int loanDays;          // days allowed for current borrow (0 if not borrowed)
    std::string borrowDate; // YYYY-MM-DD, empty if not borrowed
    std::string dueDate;    // YYYY-MM-DD, empty if not borrowed

public:
    Book();
    Book(int _id, const std::string& _title, const std::string& _author);

    // getters
    int getId() const;
    std::string getTitle() const;
    std::string getAuthor() const;
    bool available() const;
    int getLoanDays() const;
    std::string getBorrowDate() const;
    std::string getDueDate() const;

    // setters
    void setAvailable(bool b);
    void setLoanDays(int days);
    void setBorrowDate(const std::string& d);
    void setDueDate(const std::string& d);

    // JSON
    friend void to_json(json& j, const Book& b);
    friend void from_json(const json& j, Book& b);
};

// ---------------- MEMBER BASE CLASS ----------------

class Member {
protected:
    int id;
    std::string name;
    std::vector<int> borrowedBooks;
    MemberStatus status;

    Member(int _id, const std::string& _name,
           const std::vector<int>& borrowed = {},
           MemberStatus _status = MemberStatus::Active);

public:
    virtual ~Member() = default;

    int getId() const;
    std::string getName() const;
    const std::vector<int>& getBorrowedBooks() const;

    MemberStatus getStatus() const;
    void setStatus(MemberStatus s);

    void borrowBook(int bookId);
    void returnBook(int bookId);

    virtual MemberType getType() const = 0;

    // Base JSON serialization (uses virtual getType())
    virtual json toJson() const;

    // Factory to create proper derived type from JSON
    static std::unique_ptr<Member> fromJson(const json& j);
};

// ---------------- DERIVED CLASSES ----------------

class Student : public Member {
public:
    Student(int id, const std::string& name,
            const std::vector<int>& borrowed = {},
            MemberStatus status = MemberStatus::Active);
    MemberType getType() const override;
};

class Teacher : public Member {
public:
    Teacher(int id, const std::string& name,
            const std::vector<int>& borrowed = {},
            MemberStatus status = MemberStatus::Active);
    MemberType getType() const override;
};

class Admin : public Member {
public:
    Admin(int id, const std::string& name,
          const std::vector<int>& borrowed = {},
          MemberStatus status = MemberStatus::Active);
    MemberType getType() const override;
};

// ---------------- LIBRARY CLASS ----------------

class Library {
private:
    std::vector<Book> books;
    std::vector<std::unique_ptr<Member>> members;

    std::string booksFilePath;
    std::string membersFilePath;

    int nextBookId;

    int nextMemberId;     // generic (not much used now)
    int nextStudentId;    // e.g. start from 2000
    int nextTeacherId;    // e.g. start from 3000
    int nextAdminId;      // e.g. start from 1000

    bool isAdmin(int memberId) const;

public:
    Library(const std::string& booksFile,
            const std::string& membersFile);

    void load();
    void save() const;

    // Book operations
    bool addBook(const std::string& title, const std::string& author, int adminId);
    void listBooks() const;
    bool borrowBook(int bookId, int memberId);
    bool returnBook(int bookId, int memberId);
    
    // ---- Search Functions ----
    std::vector<Book*> searchBooksByTitle(const std::string& title);
    std::vector<Book*> searchBooksByAuthor(const std::string& author);
    Book* searchBookById(int id);

    // ---- Book Suggestions (fuzzy search) ----
    std::vector<Book*> suggestBooks(const std::string& query);

    // Member operations
    bool addMember(const std::string& name, MemberType type, int adminId);
    void listMembers() const;
    bool changeMemberStatus(int memberId, MemberStatus newStatus, int adminId);
    bool renewBook(int bookId, int memberId);   // 🔹 NEW

    // ---- Member Search ----
    std::vector<Member*> searchMembersByName(const std::string& name);
    Member* searchMemberById(int id);
    std::vector<Member*> filterMembersByType(MemberType type);

    // helpers
    Book* findBook(int id);
    Member* findMember(int id);
};