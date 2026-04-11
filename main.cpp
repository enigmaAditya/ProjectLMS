#include <iostream>
#include "library.h"
#include "utils.h"

// Helper Functions for User Input
MemberType chooseMemberType() {
    int choice = utils::getIntInput("Choose member type:\n1. Student\n2. Teacher\n3. Admin\n> ");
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
    int choice = utils::getIntInput("Choose member status:\n1. Active\n2. Inactive\n3. Suspended\n4. Blacklisted\n> ");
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

BookCategory chooseBookCategory() {
    int choice = utils::getIntInput("Choose book category:\n1. Programming\n2. DSA\n3. Science\n4. Fiction\n5. NonFiction\n6. History\n7. Other\n> ");
    switch (choice) {
        case 1: return BookCategory::Programming;
        case 2: return BookCategory::DSA;
        case 3: return BookCategory::Science;
        case 4: return BookCategory::Fiction;
        case 5: return BookCategory::NonFiction;
        case 6: return BookCategory::History;
        case 7: return BookCategory::Other;
        default:
            std::cout << "Invalid choice, defaulting to Other.\n";
            return BookCategory::Other;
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
    Library lib("books.json", "members.json", "config.json");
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
        std::cout << "9. Search Books\n";
        std::cout << "10. Search Members\n";
        std::cout << "11. List Books by Category\n";   // 🔹 NEW
        std::cout << "0. Exit\n";
        
        int choice = utils::getIntInput("Choose: ");

        if (choice == 0) {
            lib.save();
            std::cout << "Data saved. Exiting...\n";
            break;
        }

        switch (choice) {
            case 1: {   // Add Book
                int adminId = utils::getIntInput("Enter Admin ID: ");
                std::string title = utils::getStringInput("Enter title: ");
                std::string author = utils::getStringInput("Enter author: ");
                BookCategory cat = chooseBookCategory();
                lib.addBook(title, author, cat, adminId);
                break;
            }

            case 2:
                lib.listBooks();
                break;

            case 3: {   // Add Member
                int adminId = utils::getIntInput("Enter Admin ID: ");
                std::string name = utils::getStringInput("Enter member name: ");
                MemberType type = chooseMemberType();
                lib.addMember(name, type, adminId);
                break;
            }

            case 4:
                lib.listMembers();
                break;

            case 5: {   // Borrow Book (Book-first flow)
                int bookId = utils::getIntInput("Enter book ID to borrow: ");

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
                int memberId = utils::getIntInput("Enter member ID: ");
                lib.borrowBook(bookId, memberId);
                break;
            }

            case 6: {   // Return Book (member-first flow)
                int memberId = utils::getIntInput("Enter member ID: ");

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

                int bookId = utils::getIntInput("Enter book ID to return from the above list: ");
                lib.returnBook(bookId, memberId);
                break;
            }

            case 7: {   // Change member status (Admin only)
                int adminId = utils::getIntInput("Enter Admin ID: ");
                int memberId = utils::getIntInput("Enter Member ID whose status you want to change: ");
                MemberStatus newStatus = chooseMemberStatus();
                lib.changeMemberStatus(memberId, newStatus, adminId);
                break;
            }

            case 8: {   // Renew Book (member-first flow)
                int memberId = utils::getIntInput("Enter member ID: ");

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

                int bookId = utils::getIntInput("Enter book ID to renew from the above list: ");
                lib.renewBook(bookId, memberId);
                break;
            }

            case 9: {
                std::cout << "\n===== Search Books =====\n";
                int s = utils::getIntInput("1. Search by Title\n2. Search by Author\n3. Search by Book ID\n> ");

                if (s == 1) {
                    std::string key = utils::getStringInput("Enter title keyword: ");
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
                    std::string key = utils::getStringInput("Enter author keyword: ");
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
                    int id = utils::getIntInput("Enter book ID: ");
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
                int s = utils::getIntInput("1. Search by Name\n2. Search by Member ID\n3. Filter by Member Type\n> ");

                if (s == 1) {
                    std::string key = utils::getStringInput("Enter name keyword: ");
                    auto results = lib.searchMembersByName(key);
                    printMemberList(results);
                }
                else if (s == 2) {
                    int id = utils::getIntInput("Enter Member ID: ");
                    Member* m = lib.searchMemberById(id);
                    if (!m) {
                        std::cout << "Member not found.\n";
                    } else {
                        printMemberList({m});
                    }
                }
                else if (s == 3) {
                    int t = utils::getIntInput("Choose type:\n1. Student\n2. Teacher\n3. Admin\n> ");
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

            case 11: {   // List books by category
                BookCategory cat = chooseBookCategory();
                auto results = lib.filterBooksByCategory(cat);
                if (results.empty()) {
                    std::cout << "No books found in category: "
                            << categoryToString(cat) << ".\n";
                } else {
                    printBookList(results);
                }
                break;
            }

            default:
                std::cout << "Invalid choice.\n";
        }
    }

    return 0;
}