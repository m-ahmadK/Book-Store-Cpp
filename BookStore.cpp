#include<iostream>
#include<fstream> 
#include<string> 
#include<windows.h>
#include<conio.h> 

using namespace std;

struct Book {
    string title;
    string author;
    float price;
    int quantity;
};

const string BOOK_FILE = "BOOKSTORE.txt";
const string SALES_FILE = "SALES_REPORT.txt";
const string ADMIN_PASSWORD = "password";
const string ADMIN_NAME = "ahmad";

void adminMenu();
void userMenu();
void addBook();
void modifyBook();
void deleteBook();
void checkAllBooks();
void sellBook();    
void searchBook();
void viewSalesReport();
void bubbleSort(Book books[], int n);

int main() {
    while (true) {
        system("cls");
        system("color f0");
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
            cin.clear();
            cin.ignore(10000, '\n');
        }

        switch (choice) {
            case 1: {
                string user, pass;
                system("cls");
                cout << "\n\t\t\t--- ADMIN LOGIN ---" << endl;
                cout << "\t\tUsername: "; cin >> user;
                cout << "\t\tPassword: "; cin >> pass;
                if (user == ADMIN_NAME && pass == ADMIN_PASSWORD) {
                    adminMenu();
                } else {
                    cout << "\nInvalid credentials! Press any key to return...";
                    getch();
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
        system("cls");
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
        cin >> choice;
        if (choice == 7) break;

        switch (choice) {
            case 1: addBook(); break;
            case 2: modifyBook(); break;
            case 3: deleteBook(); break;
            case 4: checkAllBooks(); break;
            case 5: searchBook(); break;
            case 6: viewSalesReport(); break;
            default: cout << "Invalid choice!"; getch();
        }
    }
}

void userMenu() {
    while (true) {
        system("cls");
        cout << "\t\t\t--- CUSTOMER SHOPPING PANEL ---" << endl;
        cout << "\t\t1. Browse Catalog" << endl;
        cout << "\t\t2. Buy a Book" << endl;
        cout << "\t\t3. Search for a Book" << endl;
        cout << "\t\t4. Back to Main Menu" << endl;
        cout << "\t\tChoice: ";

        int choice;
        cin >> choice;
        if (choice == 4) break;

        switch (choice) {
            case 1: checkAllBooks(); break;
            case 2: sellBook(); break;
            case 3: searchBook(); break;
            default: cout << "Invalid choice!"; getch();
        }
    }
}

void addBook() {
    system("cls");
    ofstream outFile(BOOK_FILE.c_str(), ios::app);
    Book b;
    cout << "--- ADD TO CATALOG ---" << endl;
    cout << "Enter Title: "; cin.ignore(); getline(cin, b.title);
    cout << "Enter Author: "; getline(cin, b.author);
    cout << "Enter Price: "; cin >> b.price;
    cout << "Enter Quantity: "; cin >> b.quantity;

    outFile << b.title << "," << b.author << "," << b.price << "," << b.quantity << endl;
    outFile.close();
    cout << "\nBook added successfully! Press any key...";
    getch();
}

void sellBook() {
    system("cls");
    ifstream inFile(BOOK_FILE.c_str());
    ofstream tempFile("temp.txt");
    ofstream salesFile(SALES_FILE.c_str(), ios::app);
    string searchTitle;
    Book b;
    bool found = false;

    cout << "--- PURCHASE TERMINAL ---" << endl;
    cout << "Enter book title to buy: ";
    cin.ignore();
    getline(cin, searchTitle);

    while (getline(inFile, b.title, ',')) {
        getline(inFile, b.author, ',');
        inFile >> b.price; inFile.ignore();
        inFile >> b.quantity; inFile.ignore();

        if (b.title == searchTitle) {
            found = true;
            if (b.quantity > 0) {
                int buyQty;
                cout << "\nBook Found! Price per copy: $" << b.price << endl;
                cout << "Current Stock: " << b.quantity << endl;
                cout << "How many copies would you like to buy? ";
                cin >> buyQty;

                if (buyQty <= b.quantity) {
                    float totalBill = b.price * buyQty;
                    b.quantity -= buyQty;
                    salesFile << b.title << "," << buyQty << "," << totalBill << endl;
                    cout << "\n--- TRANSACTION SUCCESSFUL ---" << endl;
                    cout << "Total Bill: $" << totalBill << endl;
                } else {
                    cout << "\nError: Not enough stock for that quantity!" << endl;
                }
            } else {
                cout << "\nSORRY: '" << b.title << "' is currently OUT OF STOCK!" << endl;
            }
        }
        tempFile << b.title << "," << b.author << "," << b.price << "," << b.quantity << endl;
    }

    inFile.close();
    tempFile.close();
    salesFile.close();
    remove(BOOK_FILE.c_str());
    rename("temp.txt", BOOK_FILE.c_str());

    if (!found) cout << "\nThis book is not in our records." << endl;
    cout << "\nPress any key...";
    getch();
}

void searchBook() {
    system("cls");
    ifstream inFile(BOOK_FILE.c_str());
    string search;
    Book b;
    bool found = false;

    cout << "Enter Title to Search: ";
    cin.ignore();
    getline(cin, search);

    while (getline(inFile, b.title, ',')) {
        getline(inFile, b.author, ',');
        inFile >> b.price; inFile.ignore();
        inFile >> b.quantity; inFile.ignore();

        if (b.title == search) {
            cout << "\nMatch Found!" << endl;
            cout << "Title: " << b.title << "\nAuthor: " << b.author << "\nPrice: $" << b.price << "\nStock: ";
            if (b.quantity <= 0) cout << "OUT OF STOCK" << endl;
            else cout << b.quantity << endl;
            found = true;
            break;
        }
    }
    if (!found) cout << "Book not found." << endl;
    inFile.close();
    getch();
}

void checkAllBooks() {
    system("cls");
    ifstream inFile(BOOK_FILE.c_str());
    Book books[100];
    int n = 0;

    while (n < 100 && getline(inFile, books[n].title, ',')) {
        getline(inFile, books[n].author, ',');
        inFile >> books[n].price; inFile.ignore();
        inFile >> books[n].quantity; inFile.ignore();
        n++;
    }
    inFile.close();

    bubbleSort(books, n);

    cout << "--- STORE INVENTORY (Alphabetical) ---" << endl;
    cout << "Title\t\tAuthor\t\tPrice\t\tStock" << endl;
    cout << "--------------------------------------------------------" << endl;
    for (int i = 0; i < n; i++) {
        cout << books[i].title << "\t\t" << books[i].author << "\t\t$" << books[i].price << "\t\t";
        if (books[i].quantity <= 0) cout << "OUT OF STOCK" << endl;
        else cout << books[i].quantity << endl;
    }
    cout << "\nPress any key to return...";
    getch();
}

void bubbleSort(Book books[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (books[j].title > books[j + 1].title) {
                swap(books[j], books[j + 1]);
            }
        }
    }
}

void viewSalesReport() {
    system("cls");
    ifstream inFile(SALES_FILE.c_str());
    string title;
    int qty;
    float total;
    float grandTotal = 0;

    cout << "--- REVENUE AND SALES REPORT ---" << endl;
    cout << "Book Title\t\tQty Sold\tTotal Revenue" << endl;
    cout << "--------------------------------------------------------" << endl;

    while (getline(inFile, title, ',')) {
        inFile >> qty; inFile.ignore();
        inFile >> total; inFile.ignore();
        cout << title << "\t\t" << qty << "\t\t$" << total << endl;
        grandTotal += total;
    }
    inFile.close();

    cout << "--------------------------------------------------------" << endl;
    cout << "TOTAL STORE EARNINGS: $" << grandTotal << endl;
    cout << "\nPress any key to return...";
    getch();
}

void modifyBook() {
    system("cls");
    ifstream inFile(BOOK_FILE.c_str());
    ofstream tempFile("temp.txt");
    string search;
    Book b;
    bool modified = false;

    cout << "Enter Title of book to modify: ";
    cin.ignore();
    getline(cin, search);

    while (getline(inFile, b.title, ',')) {
        getline(inFile, b.author, ',');
        inFile >> b.price; inFile.ignore();
        inFile >> b.quantity; inFile.ignore();

        if (b.title == search) {
            cout << "Enter New Price: "; cin >> b.price;
            cout << "Enter New Quantity: "; cin >> b.quantity;
            modified = true;
        }
        tempFile << b.title << "," << b.author << "," << b.price << "," << b.quantity << endl;
    }
    inFile.close();
    tempFile.close();
    remove(BOOK_FILE.c_str());
    rename("temp.txt", BOOK_FILE.c_str());

    if (modified) cout << "Book updated!";
    else cout << "Book not found!";
    getch();
}

void deleteBook() {
    system("cls");
    ifstream inFile(BOOK_FILE.c_str());
    ofstream tempFile("temp.txt");
    string search;
    Book b;
    bool found = false;

    cout << "Enter Title of book to delete: ";
    cin.ignore();
    getline(cin, search);

    while (getline(inFile, b.title, ',')) {
        getline(inFile, b.author, ',');
        inFile >> b.price; inFile.ignore();
        inFile >> b.quantity; inFile.ignore();

        if (b.title == search) {
            found = true;
            continue; 
        }
        tempFile << b.title << "," << b.author << "," << b.price << "," << b.quantity << endl;
    }
    inFile.close();
    tempFile.close();
    remove(BOOK_FILE.c_str());
    rename("temp.txt", BOOK_FILE.c_str());

    if (found) cout << "Book removed from inventory!";
    else cout << "Book not found!";
    getch();
}