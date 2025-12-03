#include <iostream>
#include "library.h"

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
            case 1: {   // Add Book (Admin only)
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

            case 3: {   // Add Member (Admin only)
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

            case 5: {
                int bookId, memberId;
                std::cout << "Enter book ID to borrow: ";
                std::cin >> bookId;
                std::cout << "Enter member ID: ";
                std::cin >> memberId;
                lib.borrowBook(bookId, memberId);
                break;
            }

            case 6: {
                int bookId, memberId;
                std::cout << "Enter book ID to return: ";
                std::cin >> bookId;
                std::cout << "Enter member ID: ";
                std::cin >> memberId;
                lib.returnBook(bookId, memberId);
                break;
            }

            default:
                std::cout << "Invalid choice.\n";
        }
    }

    return 0;
}
