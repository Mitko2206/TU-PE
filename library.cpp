// =====================================================================
//  Library - base class Library and derived class BookInfo
//  Data is read from the file library.txt (if it is missing,
//  it is created with sample data).
// =====================================================================
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstring>
#include <string>
#include <sstream>
using namespace std;

// ---------------------------------------------------------------------
//  Helper structure for a date
// ---------------------------------------------------------------------
struct Date {
    int day, month, year;

    Date(int d = 0, int m = 0, int y = 0) : day(d), month(m), year(y) {}

    bool isEmpty() const { return day == 0 && month == 0 && year == 0; }

    bool operator==(const Date& o) const {
        return day == o.day && month == o.month && year == o.year;
    }

    bool isValid() const {
        if (year < 1 || month < 1 || month > 12 || day < 1) return false;
        int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        if (leap) dim[1] = 29;
        return day <= dim[month - 1];
    }
};

ostream& operator<<(ostream& os, const Date& d) {
    if (d.isEmpty()) return os << "-";
    char old = os.fill('0');
    os << setw(2) << d.day << '.' << setw(2) << d.month << '.' << d.year;
    os.fill(old);
    return os;
}

// Input format: dd.mm.yyyy
istream& operator>>(istream& is, Date& d) {
    char c1, c2;
    is >> d.day >> c1 >> d.month >> c2 >> d.year;
    if (is && (c1 != '.' || c2 != '.')) is.setstate(ios::failbit);
    return is;
}

// ---------------------------------------------------------------------
//  Helper function - copies a C string into dynamic memory
// ---------------------------------------------------------------------
static char* copyStr(const char* s) {
    if (!s) s = "";
    char* p = new char[strlen(s) + 1];
    strcpy(p, s);
    return p;
}

// =====================================================================
//  BASE CLASS: Library
//    1) number of book titles
//    2) array of titles (pointers to C strings)
// =====================================================================
class Library {
protected:
    int    count;    // number of titles
    char** titles;   // array of pointers to the titles

    // Adds a new title (the array is resized)
    void addTitle(const char* t) {
        char** tmp = new char*[count + 1];
        for (int i = 0; i < count; i++) tmp[i] = titles[i];
        tmp[count] = copyStr(t);
        delete[] titles;
        titles = tmp;
        count++;
    }

    void freeTitles() {
        for (int i = 0; i < count; i++) delete[] titles[i];
        delete[] titles;
        titles = nullptr;
        count = 0;
    }

    void copyTitles(const Library& o) {
        count  = o.count;
        titles = count ? new char*[count] : nullptr;
        for (int i = 0; i < count; i++) titles[i] = copyStr(o.titles[i]);
    }

public:
    Library() : count(0), titles(nullptr) {}

    Library(int n, const char* const* t) : count(0), titles(nullptr) {
        for (int i = 0; i < n; i++) addTitle(t[i]);
    }

    Library(const Library& o) { copyTitles(o); }

    Library& operator=(const Library& o) {
        if (this != &o) {
            freeTitles();
            copyTitles(o);
        }
        return *this;
    }

    virtual ~Library() { freeTitles(); }

    int getCount() const { return count; }
    const char* getTitle(int i) const {
        return (i >= 0 && i < count) ? titles[i] : "";
    }

    friend ostream& operator<<(ostream& os, const Library& lib);
};

ostream& operator<<(ostream& os, const Library& lib) {
    os << "Number of titles: " << lib.count << '\n';
    for (int i = 0; i < lib.count; i++)
        os << "  " << i + 1 << ". " << lib.titles[i] << '\n';
    return os;
}

// =====================================================================
//  DERIVED CLASS: BookInfo - information about each book
//    1) author name(s)
//    2) key - whether the book is available
//    3) date of borrowing
//  (element i of every array refers to the title titles[i])
// =====================================================================
class BookInfo : public Library {
    char** authors;    // author(s), separated by commas
    bool*  available;  // true = available, false = borrowed
    Date*  dates;      // borrow date (empty if the book is available)

    void freeInfo() {
        for (int i = 0; i < count; i++) delete[] authors[i];
        delete[] authors;
        delete[] available;
        delete[] dates;
        authors = nullptr; available = nullptr; dates = nullptr;
    }

    void copyInfo(const BookInfo& o) {
        int n = o.count;
        authors   = n ? new char*[n] : nullptr;
        available = n ? new bool[n]  : nullptr;
        dates     = n ? new Date[n]  : nullptr;
        for (int i = 0; i < n; i++) {
            authors[i]   = copyStr(o.authors[i]);
            available[i] = o.available[i];
            dates[i]     = o.dates[i];
        }
    }

    // Number of authors = number of commas + 1
    int authorCount(int i) const {
        int k = 1;
        for (const char* p = authors[i]; *p; p++)
            if (*p == ',') k++;
        return k;
    }

public:
    BookInfo() : Library(), authors(nullptr), available(nullptr), dates(nullptr) {}

    BookInfo(const BookInfo& o) : Library(o) { copyInfo(o); }

    BookInfo& operator=(const BookInfo& o) {
        if (this != &o) {
            freeInfo();                 // uses the old count
            Library::operator=(o);
            copyInfo(o);
        }
        return *this;
    }

    ~BookInfo() { freeInfo(); }        // afterwards ~Library() is called

    // Adds a book
    void addBook(const char* title, const char* auth, bool avail, const Date& d) {
        int n = count;
        char** na = new char*[n + 1];
        bool*  nv = new bool[n + 1];
        Date*  nd = new Date[n + 1];
        for (int i = 0; i < n; i++) {
            na[i] = authors[i]; nv[i] = available[i]; nd[i] = dates[i];
        }
        na[n] = copyStr(auth);
        nv[n] = avail;
        nd[n] = avail ? Date() : d;
        delete[] authors; delete[] available; delete[] dates;
        authors = na; available = nv; dates = nd;
        addTitle(title);                // increases count
    }

    // -------------------- file handling --------------------
    // Format: first line - number of books, then 4 lines per book:
    //   title / author(s) / 1 or 0 (available) / date dd.mm.yyyy or -
    bool loadFromFile(const char* fname) {
        ifstream in(fname);
        if (!in) return false;
        freeInfo();
        freeTitles();

        int n;
        string line;
        if (!(in >> n)) return false;
        getline(in, line);              // end of the first line

        for (int i = 0; i < n; i++) {
            string title, auth, availStr, dateStr;
            if (!getline(in, title) || !getline(in, auth) ||
                !getline(in, availStr) || !getline(in, dateStr))
                break;
            bool avail = (availStr == "1");
            Date d;
            if (!avail) {
                Date tmp;
                istringstream ss(dateStr);   // use operator>> for Date
                if (ss >> tmp) d = tmp;
            }
            addBook(title.c_str(), auth.c_str(), avail, d);
        }
        return true;
    }

    bool saveToFile(const char* fname) const {
        ofstream out(fname);
        if (!out) return false;
        out << count << '\n';
        for (int i = 0; i < count; i++) {
            out << titles[i] << '\n'
                << authors[i] << '\n'
                << (available[i] ? 1 : 0) << '\n'
                << dates[i] << '\n';
        }
        return true;
    }

    // -------------------- output --------------------
    void printBook(ostream& os, int i) const {
        os << "Title: " << titles[i] << '\n'
           << "  Author(s): " << authors[i] << '\n'
           << "  Status   : " << (available[i] ? "available" : "borrowed") << '\n';
        if (!available[i])
            os << "  Borrowed on: " << dates[i] << '\n';
    }

    friend ostream& operator<<(ostream& os, const BookInfo& b);

    // 1) Available books, sorted alphabetically by author
    void printAvailableSorted(ostream& os) const {
        int* idx = new int[count];
        int k = 0;
        for (int i = 0; i < count; i++)
            if (available[i]) idx[k++] = i;

        // bubble sort (by author, then by title)
        for (int i = 0; i < k - 1; i++)
            for (int j = 0; j < k - 1 - i; j++) {
                int c = strcmp(authors[idx[j]], authors[idx[j + 1]]);
                if (c > 0 || (c == 0 && strcmp(titles[idx[j]], titles[idx[j + 1]]) > 0)) {
                    int t = idx[j]; idx[j] = idx[j + 1]; idx[j + 1] = t;
                }
            }

        if (k == 0) os << "There are no available books.\n";
        for (int i = 0; i < k; i++) printBook(os, idx[i]);
        delete[] idx;
    }

    // 2) Titles of the books borrowed on a given date
    void printBorrowedOn(ostream& os, const Date& d) const {
        int found = 0;
        for (int i = 0; i < count; i++)
            if (!available[i] && dates[i] == d) {
                os << "  " << ++found << ". " << titles[i] << '\n';
            }
        if (!found) os << "No books were borrowed on " << d << ".\n";
    }

    // 3) Saves the books with more than one author to a file
    int saveMultiAuthor(const char* fname) const {
        ofstream out(fname);
        if (!out) return -1;
        int k = 0;
        out << "Books with more than one author\n"
            << "============================\n";
        for (int i = 0; i < count; i++)
            if (authorCount(i) > 1) {
                printBook(out, i);
                out << '\n';
                k++;
            }
        out << "Total: " << k << '\n';
        return k;
    }
};

ostream& operator<<(ostream& os, const BookInfo& b) {
    os << static_cast<const Library&>(b);          // data from the base class
    os << "-------------------------------------------\n";
    for (int i = 0; i < b.count; i++) {
        b.printBook(os, i);
        os << '\n';
    }
    return os;
}

// ---------------------------------------------------------------------
//  Creates a file with sample data if there is none
// ---------------------------------------------------------------------
void createSampleFile(const char* fname) {
    BookInfo b;
    b.addBook("Pod igoto",                    "Ivan Vazov",                        true,  Date());
    b.addBook("Bai Ganyo",                    "Aleko Konstantinov",                false, Date(5, 12, 2026));
    b.addBook("Tyutyun",                      "Dimitar Dimov",                     true,  Date());
    b.addBook("Programirane na C++",          "Magdalina Todorova, Petar Armyanov", true,  Date());
    b.addBook("The C++ Programming Language", "Bjarne Stroustrup",                 false, Date(5, 12, 2026));
    b.addBook("Design Patterns",              "Erich Gamma, Richard Helm, Ralph Johnson, John Vlissides", false, Date(1, 12, 2026));
    b.addBook("Vreme razdelno",               "Anton Donchev",                     true,  Date());
    b.addBook("Structure and Interpretation of Computer Programs",
                                              "Harold Abelson, Gerald Sussman",    false, Date(5, 12, 2026));
    b.addBook("Zheleznyat svetilnik",         "Dimitar Talev",                     true,  Date());
    b.saveToFile(fname);
}

// =====================================================================
int main() {
    const char* DATA_FILE  = "library.txt";
    const char* MULTI_FILE = "multi_authors.txt";

    BookInfo lib;
    if (!lib.loadFromFile(DATA_FILE)) {
        cout << "File " << DATA_FILE << " not found - creating it with sample data.\n\n";
        createSampleFile(DATA_FILE);
        if (!lib.loadFromFile(DATA_FILE)) {
            cerr << "Error reading " << DATA_FILE << '\n';
            return 1;
        }
    }

    cout << "========== ALL BOOKS ==========\n" << lib;

    // 1)
    cout << "\n===== 1) AVAILABLE BOOKS (sorted by author) =====\n";
    lib.printAvailableSorted(cout);

    // 2)
    cout << "\n===== 2) BOOKS BORROWED ON A GIVEN DATE =====\n";
    Date d;
    while (true) {
        cout << "Enter a date (dd.mm.yyyy): ";
        if (cin >> d && d.isValid()) break;
        if (cin.eof()) return 1;
        cout << "Invalid date! Please try again.\n";
        cin.clear();
        cin.ignore(10000, '\n');
    }
    cout << "Borrowed on " << d << ":\n";
    lib.printBorrowedOn(cout, d);

    // 3)
    cout << "\n===== 3) BOOKS WITH MORE THAN ONE AUTHOR =====\n";
    int k = lib.saveMultiAuthor(MULTI_FILE);
    if (k < 0) cerr << "Error writing to " << MULTI_FILE << '\n';
    else       cout << "Saved " << k << " book(s) to the file " << MULTI_FILE << ".\n";

    return 0;
}
