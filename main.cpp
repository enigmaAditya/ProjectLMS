#include <iostream>
#include "library.h"

// Helper Functions for User Input
MemberType chooseMemberType() {
    int choice;
    std::cout << "Choose member type:\n";
    std::cout << "1. Student\n2. Teacher\n3. Admin\n> ";
    std::cin >> choice;

    switch (choice) {
        case 1: return MemberType::Student;
        case 2: return MemberType::Teacher;
        case 3: return MemberType::Admin;
        default:
            std::cout << "Invalid choice, defaulting to Student.\n";
            return MemberType::Student;
    }
}

MemberStatus chooseMemberStatus() {
    int choice;
    std::cout << "Choose member status:\n";
    std::cout << "1. Active\n";
    std::cout << "2. Inactive\n";
    std::cout << "3. Suspended\n";
    std::cout << "4. Blacklisted\n";
    std::cout << "> ";
    std::cin >> choice;

    switch (choice) {
        case 1: return MemberStatus::Active;
        case 2: return MemberStatus::Inactive;
        case 3: return MemberStatus::Suspended;
        case 4: return MemberStatus::Blacklisted;
        default:
            std::cout << "Invalid choice, defaulting to Active.\n";
            return MemberStatus::Active;
    }
}

// Helper Functions  for Displaying Information
void showBorrowedBooksForMember(Library& lib, int memberId) {
    Member* m = lib.findMember(memberId);
    if (!m) {
        std::cout << "Member not found.\n";
        return;
    }

    const auto& bor = m->getBorrowedBooks();
    if (bor.empty()) {
        std::cout << "This member has not borrowed any books.\n";
        return;
    }

    std::cout << "Books borrowed by member ID " << memberId
              << " (" << m->getName() << "):\n";

    for (int bookId : bor) {
        Book* b = lib.findBook(bookId);
        if (!b) continue;

        std::cout << "  ID: " << b->getId()
                  << " | Title: " << b->getTitle()
                  << " | Author: " << b->getAuthor();

        if (!b->available()) {
            std::cout << " | Due: " << b->getDueDate();
        }

        std::cout << "\n";
    }
}

void printBookList(const std::vector<Book*>& results) {
    if (results.empty()) {
        std::cout << "No books found.\n";
        return;
    }

    for (auto* b : results) {
        std::cout << "ID: " << b->getId()
                  << " | Title: " << b->getTitle()
                  << " | Author: " << b->getAuthor()
                  << " | " << (b->available() ? "Available" : "Borrowed");
        if (!b->available()) {
            std::cout << " | Due: " << b->getDueDate();
        }
        std::cout << "\n";
    }
}

void printMemberList(const std::vector<Member*>& results) {
    if (results.empty()) {
        std::cout << "No members found.\n";
        return;
    }

    for (auto* m : results) {
        std::cout << "ID: " << m->getId()
                  << " | Name: " << m->getName()
                  << " | Type: " << memberTypeToString(m->getType())
                  << " | Status: " << statusToString(m->getStatus())
                  << " | Borrowed: ";

        const auto& bor = m->getBorrowedBooks();
        if (bor.empty()) std::cout << "None";
        else {
            for (int id : bor) std::cout << id << " ";
        }
        std::cout << "\n";
    }
}

int main() {
    Library lib("books.json", "members.json");
    lib.load();

    while (true) {
        std::cout << "\n===== Library Management System =====\n";
        std::cout << "1. Add Book (Admin only)\n";
        std::cout << "2. List Books\n";
        std::cout << "3. Add Member (Admin only)\n";
        std::cout << "4. List Members\n";
        std::cout << "5. Borrow Book\n";
        std::cout << "6. Return Book\n";
        std::cout << "7. Change Member Status (Admin only)\n";
        std::cout << "8. Renew Book\n";
        std::cout << "9. Search Books\n";             // 🔹 NEW
        std::cout << "10. Search Members\n";          // 🔹 NEW
        std::cout << "0. Exit\n";
        std::cout << "Choose: ";

        int choice;
        std::cin >> choice;

        if (choice == 0) {
            lib.save();
            std::cout << "Data saved. Exiting...\n";
            break;
        }

        switch (choice) {
            case 1: {   // Add Book
                int adminId;
                std::cout << "Enter Admin ID: ";
                std::cin >> adminId;

                std::string title, author;
                std::cout << "Enter title: ";
                std::cin.ignore();
                std::getline(std::cin, title);
                std::cout << "Enter author: ";
                std::getline(std::cin, author);

                lib.addBook(title, author, adminId);
                break;
            }

            case 2:
                lib.listBooks();
                break;

            case 3: {   // Add Member
                int adminId;
                std::cout << "Enter Admin ID: ";
                std::cin >> adminId;

                std::string name;
                std::cout << "Enter member name: ";
                std::cin.ignore();
                std::getline(std::cin, name);

                MemberType type = chooseMemberType();
                lib.addMember(name, type, adminId);
                break;
            }

            case 4:
                lib.listMembers();
                break;

            case 5: {   // Borrow Book (Book-first flow)

                int bookId;
                std::cout << "Enter book ID to borrow: ";
                std::cin >> bookId;

                // Step 1: Check book existence + availability
                Book* book = lib.findBook(bookId);
                if (!book) {
                    std::cout << "Book not found.\n";
                    break;
                }
                if (!book->available()) {
                    std::cout << "This book is currently not available (already borrowed).\n";
                    break;
                }
                // Step 2: Only if book OK, ask for member
                int memberId;
                std::cout << "Enter member ID: ";
                std::cin >> memberId;
                lib.borrowBook(bookId, memberId);
                break;
            }

            case 6: {   // Return Book (member-first flow)

                int memberId;
                std::cout << "Enter member ID: ";
                std::cin >> memberId;

                Member* m = lib.findMember(memberId);
                if (!m) {
                    std::cout << "Member not found.\n";
                    break;
                }

                const auto& bor = m->getBorrowedBooks();
                if (bor.empty()) {
                    std::cout << "This member has not borrowed any books.\n";
                    break;
                }

                // Show all books this member has
                showBorrowedBooksForMember(lib, memberId);

                int bookId;
                std::cout << "Enter book ID to return from the above list: ";
                std::cin >> bookId;

                lib.returnBook(bookId, memberId);
                break;
            }

            case 7: {   // Change member status (Admin only)
                int adminId;
                std::cout << "Enter Admin ID: ";
                std::cin >> adminId;

                int memberId;
                std::cout << "Enter Member ID whose status you want to change: ";
                std::cin >> memberId;

                MemberStatus newStatus = chooseMemberStatus();
                lib.changeMemberStatus(memberId, newStatus, adminId);
                break;
            }

            case 8: {   // Renew Book (member-first flow)

                int memberId;
                std::cout << "Enter member ID: ";
                std::cin >> memberId;

                Member* m = lib.findMember(memberId);
                if (!m) {
                    std::cout << "Member not found.\n";
                    break;
                }

                const auto& bor = m->getBorrowedBooks();
                if (bor.empty()) {
                    std::cout << "This member has not borrowed any books.\n";
                    break;
                }

                // Show all books this member has
                showBorrowedBooksForMember(lib, memberId);

                int bookId;
                std::cout << "Enter book ID to renew from the above list: ";
                std::cin >> bookId;

                lib.renewBook(bookId, memberId);
                break;
            }

            case 9: {
                std::cout << "\n===== Search Books =====\n";
                std::cout << "1. Search by Title\n";
                std::cout << "2. Search by Author\n";
                std::cout << "3. Search by Book ID\n";
                std::cout << "> ";

                int s;
                std::cin >> s;

                if (s == 1) {
                    std::cout << "Enter title keyword: ";
                    std::string key;
                    std::cin.ignore();
                    std::getline(std::cin, key);

                    auto results = lib.searchBooksByTitle(key);
                    if (results.empty()) {
                        std::cout << "No books found with that title.\n";

                        auto suggestions = lib.suggestBooks(key);
                        if (!suggestions.empty()) {
                            std::cout << "Did you mean:\n";
                            printBookList(suggestions);
                        }
                    } else {
                        printBookList(results);
                    }

                }
                else if (s == 2) {
                    std::cout << "Enter author keyword: ";
                    std::string key;
                    std::cin.ignore();
                    std::getline(std::cin, key);

                    auto results = lib.searchBooksByAuthor(key);
                    if (results.empty()) {
                        std::cout << "No books found for that author.\n";

                        auto suggestions = lib.suggestBooks(key);
                        if (!suggestions.empty()) {
                            std::cout << "Did you mean:\n";
                            printBookList(suggestions);
                        }
                    } else {
                        printBookList(results);
                    }

                }
                else if (s == 3) {
                    std::cout << "Enter book ID: ";
                    int id;
                    std::cin >> id;

                    Book* b = lib.searchBookById(id);
                    if (!b) {
                        std::cout << "Book not found.\n";
                    } else {
                        printBookList({b});
                    }
                }
                else {
                    std::cout << "Invalid choice.\n";
                }

                break;
            }

            case 10: {
                std::cout << "\n===== Search Members =====\n";
                std::cout << "1. Search by Name\n";
                std::cout << "2. Search by Member ID\n";
                std::cout << "3. Filter by Member Type\n";
                std::cout << "> ";

                int s;
                std::cin >> s;

                if (s == 1) {
                    std::cout << "Enter name keyword: ";
                    std::string key;
                    std::cin.ignore();
                    std::getline(std::cin, key);

                    auto results = lib.searchMembersByName(key);
                    printMemberList(results);
                }
                else if (s == 2) {
                    std::cout << "Enter Member ID: ";
                    int id;
                    std::cin >> id;

                    Member* m = lib.searchMemberById(id);
                    if (!m) {
                        std::cout << "Member not found.\n";
                    } else {
                        printMemberList({m});
                    }
                }
                else if (s == 3) {
                    std::cout << "Choose type:\n";
                    std::cout << "1. Student\n";
                    std::cout << "2. Teacher\n";
                    std::cout << "3. Admin\n";
                    std::cout << "> ";

                    int t;
                    std::cin >> t;

                    MemberType type = MemberType::Student;
                    if (t == 2) type = MemberType::Teacher;
                    if (t == 3) type = MemberType::Admin;

                    auto results = lib.filterMembersByType(type);
                    printMemberList(results);
                }
                else {
                    std::cout << "Invalid choice.\n";
                }

                break;
            }


            default:
                std::cout << "Invalid choice.\n";
        }
    }

    return 0;
}