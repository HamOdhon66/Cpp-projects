#include <iostream>
#include <string>
#include <vector>

using namespace std;

enum class Genre { fiction, nonfiction, periodical, biography, children };
enum class Activity { checkOut, checkIn };

string genreName(Genre genre)
{
    switch (genre)
    {
        case Genre::fiction:    return "Fiction";
        case Genre::nonfiction: return "Nonfiction";
        case Genre::periodical: return "Periodical";
        case Genre::biography:  return "Biography";
        case Genre::children:   return "Children";
    }
    return "Unknown";
}

class Book
{
private:
    string isbn, title, author;
    int copyrightDate;
    bool checkedOut = false;
    string borrowerCard;
    Genre genre;

public:
    Book(string id, string bookTitle, string bookAuthor, int year, Genre bookGenre)
        : isbn(id), title(bookTitle), author(bookAuthor),
          copyrightDate(year), genre(bookGenre) {}

    string getISBN() const { return isbn; }
    string getTitle() const { return title; }
    string getAuthor() const { return author; }
    int getCopyrightDate() const { return copyrightDate; }
    Genre getGenre() const { return genre; }
    bool isCheckedOut() const { return checkedOut; }
    string getBorrowerCard() const { return borrowerCard; }

    bool checkOut(const string& card)
    {
        if (checkedOut) return false;
        checkedOut = true;
        borrowerCard = card;
        return true;
    }

    bool checkIn()
    {
        if (!checkedOut) return false;
        checkedOut = false;
        borrowerCard.clear();
        return true;
    }

    bool operator==(const Book& other) const { return isbn == other.isbn; }
    bool operator!=(const Book& other) const { return !(*this == other); }

    friend ostream& operator<<(ostream& out, const Book& book)
    {
        out << "Title: " << book.title
            << "\nAuthor: " << book.author
            << "\nISBN: " << book.isbn
            << "\nGenre: " << genreName(book.genre);
        return out;
    }
};

class Patron
{
private:
    string userName, cardNumber;
    int owedFees;

public:
    Patron(string name, string card, int fees = 0)
        : userName(name), cardNumber(card), owedFees(fees) {}

    string getUserName() const { return userName; }
    string getCardNumber() const { return cardNumber; }
    int getOwedFees() const { return owedFees; }
    bool owesFees() const { return owedFees > 0; }
    void setOwedFees(int fees) { owedFees = fees; }
};

class Transaction
{
private:
    Book book;
    Patron patron;
    Activity activity;
    string date;

public:
    Transaction(Book b, Patron p, Activity action, string transactionDate)
        : book(b), patron(p), activity(action), date(transactionDate) {}
};

class Library
{
private:
    vector<Book> books;
    vector<Patron> patrons;
    vector<Transaction> transactions;

    Book* findBook(const string& isbn)
    {
        for (Book& book : books)
            if (book.getISBN() == isbn) return &book;
        return nullptr;
    }

    Patron* findPatron(const string& card)
    {
        for (Patron& patron : patrons)
            if (patron.getCardNumber() == card) return &patron;
        return nullptr;
    }

public:
    void addBook(const Book& book) { books.push_back(book); }
    void addPatron(const Patron& patron) { patrons.push_back(patron); }

    bool checkOutBook(const string& isbn, const string& card, const string& date)
    {
        Book* book = findBook(isbn);
        Patron* patron = findPatron(card);

        if (!book || !patron)
        {
            cout << "Book or patron not found.\n";
            return false;
        }
        if (patron->owesFees())
        {
            cout << "This patron owes fees.\n";
            return false;
        }
        if (!book->checkOut(card))
        {
            cout << "That book is already checked out.\n";
            return false;
        }

        transactions.emplace_back(*book, *patron, Activity::checkOut, date);
        cout << "Book checked out.\n";
        return true;
    }

    bool checkInBook(const string& isbn, const string& card, const string& date)
    {
        Book* book = findBook(isbn);
        Patron* patron = findPatron(card);

        if (!book || !patron)
        {
            cout << "Book or patron not found.\n";
            return false;
        }
        if (!book->isCheckedOut() || book->getBorrowerCard() != card)
        {
            cout << "This patron did not check out that book.\n";
            return false;
        }

        book->checkIn();
        transactions.emplace_back(*book, *patron, Activity::checkIn, date);
        cout << "Book checked in.\n";
        return true;
    }

    vector<string> patronsWhoOweFees() const
    {
        vector<string> names;
        for (const Patron& patron : patrons)
            if (patron.owesFees()) names.push_back(patron.getUserName());
        return names;
    }

    void listBooks() const
    {
        for (const Book& book : books)
            cout << book << "\n\n";
    }
};

int main()
{
    Library library;
    const string today = "2026-11-30";

    library.addBook(Book("101", "The Hobbit", "J.R.R. Tolkien", 1937, Genre::fiction));
    library.addBook(Book("102", "A Brief History of Time", "Stephen Hawking", 1988, Genre::nonfiction));
    library.addPatron(Patron("Amina", "1"));
    library.addPatron(Patron("Jean", "2", 5));

    int choice;
    do
    {
        cout << "\n1. List books\n2. Check out\n3. Check in\n";
        cout << "4. Patrons with fees\n0. Exit\nChoose: ";
        cin >> choice;

        if (choice == 1)
            library.listBooks();
        else if (choice == 2 || choice == 3)
        {
            string isbn, card;
            cout << "ISBN: ";
            cin >> isbn;
            cout << "Patron card number: ";
            cin >> card;

            if (choice == 2)
                library.checkOutBook(isbn, card, today);
            else
                library.checkInBook(isbn, card, today);
        }
        else if (choice == 4)
        {
            vector<string> names = library.patronsWhoOweFees();
            for (const string& name : names) cout << name << '\n';
            if (names.empty()) cout << "No patrons owe fees.\n";
        }
    }
    while (choice != 0);

    return 0;
}