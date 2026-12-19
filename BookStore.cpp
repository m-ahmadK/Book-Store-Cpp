#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;
namespace fs = std::filesystem;

struct Book {
    string title;
    string author;
    double price;
    int quantity;
};

const string BOOK_FILE = "BOOKSTORE.txt";
const string SALES_FILE = "SALES_REPORT.txt";
const string ADMIN_NAME = "ahmad";
const string AUTH_FILE = ".bookstore-admin";

bool derive(const string& password, const unsigned char* salt, unsigned char* hash) {
    return PKCS5_PBKDF2_HMAC(password.data(), password.size(), salt, 16,
                             600000, EVP_sha256(), 32, hash) == 1;
}

int setupPassword() {
    if (fs::exists(AUTH_FILE)) {
        cerr << "Administrator already configured.\n";
        return 1;
    }
    string password;
    cout << "Choose an admin password (visible input, at least 10 characters): ";
    if (!getline(cin, password) || password.size() < 10 || password.front() == ' ') return 1;
    unsigned char record[48];
    if (RAND_bytes(record, 16) != 1 || !derive(password, record, record + 16)) return 1;
    ofstream output(AUTH_FILE, ios::binary);
    output.write(reinterpret_cast<char*>(record), sizeof record);
    output.close();
    return output ? 0 : 1;
}

bool verifyPassword(const string& password) {
    unsigned char record[48], actual[32];
    ifstream input(AUTH_FILE, ios::binary);
    return input.read(reinterpret_cast<char*>(record), sizeof record)
        && input.peek() == EOF && derive(password, record, actual)
        && CRYPTO_memcmp(record + 16, actual, 32) == 0;
}

template <typename T>
bool parseNumber(const string& text, T& value) {
    istringstream stream(text);
    if (!(stream >> value) || !isfinite(value) || value < 0) return false;
    stream >> ws;
    return stream.eof();
}

bool readCatalog(vector<Book>& books) {
    ifstream input(BOOK_FILE);
    if (!input && !fs::exists(BOOK_FILE)) return true;
    string row;
    while (getline(input, row)) {
        if (row.empty() || row == "\r") continue;
        istringstream fields(row);
        Book book;
        string price, quantity;
        if (!getline(fields, book.title, ',') || book.title.empty()
            || !getline(fields, book.author, ',') || book.author.empty()
            || !getline(fields, price, ',') || !getline(fields, quantity)
            || !parseNumber(price, book.price) || !parseNumber(quantity, book.quantity)) {
            cerr << "Malformed catalog row. Catalog unchanged.\n";
            return false;
        }
        books.push_back(book);
    }
    if (!input.eof() || input.bad()) {
        cerr << "Cannot read catalog.\n";
        return false;
    }
    return true;
}

bool replaceFile(const string& path) {
    const string staged = path + ".new";
#ifdef _WIN32
    return MoveFileExA(staged.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    return std::rename(staged.c_str(), path.c_str()) == 0;
#endif
}

// A purchase stages both files before publishing the marker. On restart,
// a missing staged file means its rename already succeeded.
bool recoverPurchase() {
    if (!fs::exists(".purchase-pending")) return true;
    for (const auto& file : {BOOK_FILE, SALES_FILE}) {
        if (fs::exists(file + ".new") && !replaceFile(file)) {
            cerr << "Purchase recovery pending. Check file permissions and restart.\n";
            return false;
        }
    }
    return fs::remove(".purchase-pending");
}

bool saveCatalog(const vector<Book>& books, const string& sale = "") {
    ofstream output(BOOK_FILE + ".new");
    output << setprecision(numeric_limits<double>::max_digits10);
    for (const auto& book : books)
        output << book.title << ',' << book.author << ',' << book.price << ',' << book.quantity << '\n';
    output.close();
    if (!output) return false;
    if (sale.empty()) return replaceFile(BOOK_FILE);

    ofstream sales(SALES_FILE + ".new", ios::binary);
    if (fs::exists(SALES_FILE)) {
        ifstream old(SALES_FILE, ios::binary);
        string line;
        while (getline(old, line)) sales << line << '\n';
        if (!old.eof() || old.bad()) return false;
    }
    sales << sale << '\n';
    sales.close();
    if (!sales) return false;
    ofstream marker(".purchase-pending");
    marker.close();
    if (!marker || !recoverPurchase()) exit(1);
    return true;
}

void adminMenu();
void userMenu();
void addBook();
void modifyBook();
void deleteBook();
void checkAllBooks();
void sellBook();
void searchBook();
void viewSalesReport();


int main(int argc, char** argv) {
    if (argc == 2 && string(argv[1]) == "--setup") return setupPassword();
    if (!recoverPurchase()) return 1;
    while (true) {

        cout << "\t\t\t--------------------------------------------------------------------" << endl;
        cout << "\t\t\t---------------WELCOME TO THE SMART BOOKSTORE-----------------------" << endl;
        cout << "\t\t\t--------------------------------------------------------------------" << endl;
        cout << "\t\t\t1. Admin Login" << endl;
        cout << "\t\t\t2. Customer Menu" << endl;
        cout << "\t\t\t3. Exit" << endl;
        cout << "\t\t\tEnter your choice (1/2/3): ";

        int choice;
        while (!(cin >> choice) || choice < 1 || choice > 3) {
            cout << "Invalid input! Please enter a number between 1 and 3: ";
            if (cin.eof()) return 0;
            cin.clear();
            cin.ignore(10000, '\n');
        }

        switch (choice) {
            case 1: {
                string user, pass;

                cout << "\n\t\t\t--- ADMIN LOGIN ---" << endl;
                cout << "\t\tUsername: "; cin >> user;
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "\t\tPassword: ";
                getline(cin, pass);
                if (user == ADMIN_NAME && verifyPassword(pass)) {
                    adminMenu();
                } else {
                    cout << "\nInvalid credentials!\n";
                }
                break;
            }
            case 2:
                userMenu();
                break;
            case 3:
                cout << "\nThank you for visiting! Closing system..." << endl;
                return 0;
        }
    }
}

void adminMenu() {
    while (true) {

        cout << "\t\t\t--- ADMIN INVENTORY CONTROL ---" << endl;
        cout << "\t\t1. Add New Book" << endl;
        cout << "\t\t2. Modify Book Details" << endl;
        cout << "\t\t3. Delete Book From Store" << endl;
        cout << "\t\t4. View Total Inventory" << endl;
        cout << "\t\t5. Search Book" << endl;
        cout << "\t\t6. View Sales Report" << endl;
        cout << "\t\t7. Logout" << endl;
        cout << "\t\tChoice: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (cin.eof()) return;
            continue;
        }
        if (choice == 7) break;

        switch (choice) {
            case 1: addBook(); break;
            case 2: modifyBook(); break;
            case 3: deleteBook(); break;
            case 4: checkAllBooks(); break;
            case 5: searchBook(); break;
            case 6: viewSalesReport(); break;
            default: cout << "Invalid choice!\n";
        }
    }
}

void userMenu() {
    while (true) {

        cout << "\t\t\t--- CUSTOMER SHOPPING PANEL ---" << endl;
        cout << "\t\t1. Browse Catalog" << endl;
        cout << "\t\t2. Buy a Book" << endl;
        cout << "\t\t3. Search for a Book" << endl;
        cout << "\t\t4. Back to Main Menu" << endl;
        cout << "\t\tChoice: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (cin.eof()) return;
            continue;
        }
        if (choice == 4) break;

        switch (choice) {
            case 1: checkAllBooks(); break;
            case 2: sellBook(); break;
            case 3: searchBook(); break;
            default: cout << "Invalid choice!\n";
        }
    }
}


string prompt(const string& label) {
    cout << label;
    string text;
    getline(cin, text);
    return text;
}

bool details(Book& book) {
    if (book.title.empty() || book.author.empty() || book.title.find(',') != string::npos
        || book.author.find(',') != string::npos
        || !parseNumber(prompt("Price: "), book.price)
        || !parseNumber(prompt("Quantity: "), book.quantity)) {
        cerr << "Invalid book details.\n";
        return false;
    }
    return true;
}

void addBook() {
    vector<Book> books;
    if (!readCatalog(books)) return;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    Book book{prompt("Title: "), prompt("Author: "), 0, 0};
    if (!details(book)) return;
    books.push_back(book);
    cout << (saveCatalog(books) ? "Book added successfully!\n" : "Catalog write failed.\n");
}

void display(const Book& book) {
    cout << book.title << '\t' << book.author << "\t$" << book.price << '\t';
    if (book.quantity == 0) cout << "OUT OF STOCK";
    else cout << book.quantity;
    cout << '\n';
}

void checkAllBooks() {
    vector<Book> books;
    if (!readCatalog(books)) return;
    stable_sort(books.begin(), books.end(), [](const Book& a, const Book& b) {
        return a.title < b.title;
    });
    cout << "Title\tAuthor\tPrice\tStock\n";
    for (const auto& book : books) display(book);
}

enum class Action { Search, Modify, Remove, Sell };

void handleTitle(Action action) {
    vector<Book> books;
    if (!readCatalog(books)) return;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string title = prompt("Book title: ");
    auto item = find_if(books.begin(), books.end(), [&](const Book& book) {
        return book.title == title;
    });
    if (item == books.end()) {
        cout << "Book not found.\n";
        return;
    }
    string sale;
    switch (action) {
        case Action::Search:
            display(*item);
            return;
        case Action::Modify:
            if (!details(*item)) return;
            break;
        case Action::Remove:
            books.erase(item);
            break;
        case Action::Sell: {
            int quantity;
            if (!parseNumber(prompt("Copies: "), quantity) || quantity == 0
                || quantity > item->quantity || !isfinite(quantity * item->price)) {
                cerr << "Invalid purchase quantity or amount.\n";
                return;
            }
            item->quantity -= quantity;
            ostringstream receipt;
            receipt << title << ',' << quantity << ',' << setprecision(17) << quantity * item->price;
            sale = receipt.str();
            break;
        }
    }
    if (!saveCatalog(books, sale)) cerr << "Catalog write failed.\n";
    else if (action == Action::Sell) cout << "Sale recorded: " << sale << '\n';
    else cout << "Catalog updated.\n";
}

void searchBook() { handleTitle(Action::Search); }
void sellBook() { handleTitle(Action::Sell); }
void modifyBook() { handleTitle(Action::Modify); }
void deleteBook() { handleTitle(Action::Remove); }

void viewSalesReport() {
    ifstream input(SALES_FILE);
    double total = 0;
    string line;
    while (getline(input, line)) {
        const auto pos = line.rfind(',');
        double amount;
        if (pos == string::npos || !parseNumber(line.substr(pos + 1), amount)) {
            cerr << "Invalid sales record.\n";
            return;
        }
        cout << line << '\n';
        total += amount;
    }
    cout << "TOTAL STORE EARNINGS: $" << total << '\n';
}
