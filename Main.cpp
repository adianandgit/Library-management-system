#include <iostream>
#include <vector>
#include <fstream>
#include <ctime>
#include <sstream>
#include <map>
#include <iomanip>
#include <algorithm>
using namespace std;

// Forward declarations
class Book;
class Account;
class User;
class Student;
class Faculty;
class Librarian;
class Library;

// Global static maps for user accounts - moved before Library class
extern map<int, Student*> studentAccounts;
extern map<int, Faculty*> facultyAccounts;

// Actual definitions of the global maps
map<int, Student*> studentAccounts;
map<int, Faculty*> facultyAccounts;

// Enum for Book Status
enum class BookStatus { Available, Borrowed, Reserved };

// Book class
class Book {
public:
    string title, author, publisher, ISBN, bookId;
    int year;
    BookStatus status;
    time_t dueDate;
    string category;
    vector<pair<string, time_t>> borrowHistory; // Stores userID and borrow date
    vector<int> reservationQueue; // Stores user IDs in reservation order
    
    Book(string t, string a, string p, int y, string i, string bid, string c = "General") 
        : title(t), author(a), publisher(p), year(y), ISBN(i), bookId(bid),
          status(BookStatus::Available), dueDate(0), category(c) {}
    
    bool reserveBook(int userId) {
        if (status == BookStatus::Available) {
            cout << "Book is available. You can borrow it directly.\n";
            return false;
        }
        
        // Check if user has already reserved this book
        if (find(reservationQueue.begin(), reservationQueue.end(), userId) != reservationQueue.end()) {
            cout << "You have already reserved this book.\n";
            return false;
        }
        
        reservationQueue.push_back(userId);
        cout << "Book reserved successfully. You are number " << reservationQueue.size() << " in queue.\n";
        return true;
    }

    bool cancelReservation(int userId) {
        auto it = find(reservationQueue.begin(), reservationQueue.end(), userId);
        if (it != reservationQueue.end()) {
            reservationQueue.erase(it);
            cout << "Reservation cancelled successfully.\n";
            return true;
        }
        cout << "No reservation found for this book.\n";
        return false;
    }

    int getNextReservation() {
        if (!reservationQueue.empty()) {
            int nextUser = reservationQueue.front();
            reservationQueue.erase(reservationQueue.begin());
            return nextUser;
        }
        return -1;
    }

    int getReservationPosition(int userId) const {
        auto it = find(reservationQueue.begin(), reservationQueue.end(), userId);
        if (it != reservationQueue.end()) {
            return distance(reservationQueue.begin(), it) + 1;
        }
        return -1;
    }

    string getStatusString() const {
        switch(status) {
            case BookStatus::Available: return "Available";
            case BookStatus::Borrowed: 
                return "Borrowed" + (reservationQueue.empty() ? "" : " (" + to_string(reservationQueue.size()) + " reservations)");
            case BookStatus::Reserved: return "Reserved";
            default: return "Unknown";
        }
    }

    string getDueDateString() const {
        if (dueDate == 0) return "N/A";
        const char* timeStr = ctime(&dueDate);
        if (timeStr == nullptr) return "Invalid time";
        
        string dateStr(timeStr);
        dateStr = dateStr.substr(0, dateStr.length() - 1); // Remove newline
        time_t currentTime = time(0);
        int minutesLeft = (dueDate - currentTime) / 60;
        
        if (minutesLeft < 0) {
            return dateStr + " (Overdue by " + to_string(-minutesLeft) + " minutes)";
        } else {
            return dateStr + " (" + to_string(minutesLeft) + " minutes remaining)";
        }
    }

    void addToBorrowHistory(const string& userId) {
        borrowHistory.push_back({userId, time(0)});
    }

    string getBorrowHistory() const {
        string history;
        for (const auto& record : borrowHistory) {
            const char* timeStr = ctime(&record.second);
            if (timeStr == nullptr) {
                history += "User " + record.first + " borrowed on Invalid time\n";
                continue;
            }
            string dateStr(timeStr);
            dateStr = dateStr.substr(0, dateStr.length() - 1); // Remove newline
            history += "User " + record.first + " borrowed on " + dateStr + "\n";
        }
        return history;
    }
};

// Account class
class Account {
public:
    vector<pair<string, time_t>> borrowedBooks; // Stores ISBN and due date
    vector<pair<string, pair<time_t, time_t>>> borrowHistory; // ISBN, borrow date, return date
    vector<string> reservedBookIds; // Stores book IDs of reserved books (changed from ISBN)
    int fine;
    bool isBlocked;

    Account() : fine(0), isBlocked(false) {}

    void addReservation(const string& bookId) {
        reservedBookIds.push_back(bookId);
    }

    void removeReservation(const string& bookId) {
        auto it = find(reservedBookIds.begin(), reservedBookIds.end(), bookId);
        if (it != reservedBookIds.end()) {
            reservedBookIds.erase(it);
        }
    }

    bool hasReserved(const string& bookId) const {
        return find(reservedBookIds.begin(), reservedBookIds.end(), bookId) != reservedBookIds.end();
    }

    size_t getReservationCount() const {
        return reservedBookIds.size();
    }

    void addBook(string isbn, time_t dueDate, time_t borrowTime = 0) {
        borrowedBooks.push_back({isbn, dueDate});
        // Use provided borrow time or current time if not provided
        borrowHistory.push_back({isbn, {borrowTime == 0 ? time(0) : borrowTime, 0}});
    }

    void removeBook(string isbn) {
        auto it = find_if(borrowedBooks.begin(), borrowedBooks.end(),
                         [&](const pair<string, time_t>& b) { return b.first == isbn; });
        if (it != borrowedBooks.end()) {
            borrowedBooks.erase(it);
            // Update return date in history
            for (auto& record : borrowHistory) {
                if (record.first == isbn && record.second.second == 0) {
                    record.second.second = time(0);
                    break;
                }
            }
        }
    }

    void calculateFine() {
        time_t currentTime = time(0);
        fine = 0; // Reset fine before calculation
        for (const auto& book : borrowedBooks) {
            if (currentTime > book.second) {
                int overdueMinutes = (currentTime - book.second) / 60;
                // Charge 10 rupees per minute overdue
                fine += overdueMinutes * 10;
            }
        }
        isBlocked = (fine > 500); // Block account if fine exceeds 500 rupees
    }

    string getBorrowHistory() const {
        string history;
        for (const auto& record : borrowHistory) {
            const char* borrowTimeStr = ctime(&record.second.first);
            string borrowDate;
            if (borrowTimeStr != nullptr) {
                borrowDate = string(borrowTimeStr);
                borrowDate = borrowDate.substr(0, borrowDate.length() - 1);
            } else {
                borrowDate = "Invalid time";
            }
            
            string returnDate;
            if (record.second.second == 0) {
                returnDate = "Not returned yet";
            } else {
                const char* returnTimeStr = ctime(&record.second.second);
                if (returnTimeStr != nullptr) {
                    returnDate = string(returnTimeStr);
                    returnDate = returnDate.substr(0, returnDate.length() - 1);
                } else {
                    returnDate = "Invalid time";
                }
            }
            
            history += "ISBN: " + record.first + "\n";
            history += "  Borrowed: " + borrowDate + "\n";
            history += "  Returned: " + returnDate + "\n";
        }
        return history;
    }

    void payFine() {
        if (!borrowedBooks.empty()) {
            calculateFine();
            if (fine > 0) {
                cout << "You must return all overdue books before paying the fine.\n";
                cout << "Current overdue books:\n";
                time_t currentTime = time(0);
                for (const auto& book : borrowedBooks) {
                    if (currentTime > book.second) {
                        cout << "ISBN: " << book.first << " (Due date: " << ctime(&book.second) << ")\n";
                    }
                }
                return;
            }
        }
        cout << "Fine paid: " << fine << " rupees.\n";
        fine = 0;
        isBlocked = false;
    }

    int getFine() const {
        return fine;
    }

    bool isAccountBlocked() const {
        return isBlocked;
    }
};

// Base User class
class User {
    protected:
        string name;
        int id;
        Account* account;
    public:
        User(string n, int i) : name(n), id(i) {
            account = new Account();
        }
        virtual ~User() {
            delete account;
        }
        virtual void borrowBook(vector<Book>& books, Library& library) = 0;
        virtual void returnBook(vector<Book>& books, Library& library) = 0;
        void payFine() { account->payFine(); }
        void viewFine() { 
            account->calculateFine(); // Calculate current fines
            cout << "Outstanding fine: " << account->getFine() << " rupees.\n"; 
        }
        Account* getAccount() const { return account; }
        int getId() const { return id; }

        virtual bool reserveBook(vector<Book>& books, const string& bookId) {
            if (account->isBlocked || account->getFine() > 0) {
                cout << "Cannot reserve books until fine is cleared.\n";
                return false;
            }

            if (account->getReservationCount() >= 4) {
                cout << "Cannot reserve more than 4 books.\n";
                return false;
            }

            // Get all copies of the book with the given book ID
            vector<Book*> copies;
        for (auto& book : books) {
                if (book.bookId == bookId) {
                    copies.push_back(&book);
                }
            }

            if (copies.empty()) {
                cout << "Book not found.\n";
                return false;
            }

            // Check if any copy is available
            for (auto* book : copies) {
                if (book->status == BookStatus::Available) {
                    cout << "Book is available. You can borrow it directly.\n";
                    return false;
                }
            }

            // Find the copy with the shortest reservation queue
            Book* selectedCopy = nullptr;
            size_t minQueueSize = SIZE_MAX;
            
            for (auto* book : copies) {
                if (book->status == BookStatus::Borrowed) {
                    // Check if user has already reserved this book
                    if (find(book->reservationQueue.begin(), book->reservationQueue.end(), id) != book->reservationQueue.end()) {
                        cout << "You have already reserved this book.\n";
                        return false;
                    }
                    
                    if (book->reservationQueue.size() < minQueueSize) {
                        minQueueSize = book->reservationQueue.size();
                        selectedCopy = book;
                    }
                }
            }

            if (!selectedCopy) {
                cout << "No copies available for reservation.\n";
                return false;
            }

            // Reserve the copy with the shortest queue
            selectedCopy->reservationQueue.push_back(id);
            account->addReservation(bookId);
            cout << "Book reserved successfully. You are number " << selectedCopy->reservationQueue.size() << " in queue.\n";
            return true;
        }

        virtual bool cancelReservation(vector<Book>& books, const string& bookId) {
            bool cancelled = false;
        for (auto& book : books) {
                if (book.bookId == bookId) {
                    if (book.cancelReservation(id)) {
                        cancelled = true;
                    }
                }
            }
            if (cancelled) {
                account->removeReservation(bookId);
                return true;
            }
            cout << "No reservation found for this book.\n";
            return false;
        }

        void viewReservations(const vector<Book>& books) const {
            if (account->reservedBookIds.empty()) {
                cout << "You have no reserved books.\n";
                return;
            }

            cout << "\nYour Reservations:\n";
            cout << string(100, '-') << "\n";
            cout << left << setw(30) << "Title" 
                 << setw(20) << "Author"
                 << setw(15) << "Book ID"
                 << setw(15) << "Position" << "\n";
            cout << string(100, '-') << "\n";

            for (const auto& bookId : account->reservedBookIds) {
                bool found = false;
                for (const auto& book : books) {
                    if (book.bookId == bookId) {
                        int position = book.getReservationPosition(id);
                        if (position > 0) {
                            cout << left << setw(30) << (book.title.length() > 27 ? book.title.substr(0, 27) + "..." : book.title)
                                 << setw(20) << (book.author.length() > 17 ? book.author.substr(0, 17) + "..." : book.author)
                                 << setw(15) << book.bookId
                                 << setw(15) << position << "\n";
                            found = true;
                            break;
                        }
                    }
                }
                if (!found) {
                    cout << "Book ID " << bookId << " not found or reservation expired.\n";
                }
            }
            cout << string(100, '-') << "\n";
        }
    };
    
    // Student class
class Student : public User {
public:
    Student(string n, int i) : User(n, i) {}
    void borrowBook(vector<Book>& books, Library& library) override;
    void returnBook(vector<Book>& books, Library& library) override;
};
    

// Faculty class
class Faculty : public User {
    vector<string> borrowedBooks;
public:
    Faculty(string n, int i) : User(n, i) {}
    
    // Remove override since these are not overriding base class methods
    void payFine() { 
        cout << "Faculty members do not incur fines.\n";
    }
    
    void viewFine() {
        cout << "Faculty members do not incur fines.\n";
    }

    void borrowBook(vector<Book>& books, Library& library) override;
    void returnBook(vector<Book>& books, Library& library) override;
    
    // Override reserveBook to remove fine-related restrictions
    bool reserveBook(vector<Book>& books, const string& bookId) override {
        if (account->getReservationCount() >= 4) {
            cout << "Cannot reserve more than 4 books.\n";
            return false;
        }

        // Check for overdue books
        time_t currentTime = time(0);
        for (const auto& book : account->borrowedBooks) {
            if (currentTime - book.second > 60 * 60) {
                cout << "Cannot reserve new books. You have books overdue by more than 60 minutes.\n";
                return false;
            }
        }

        // Rest of the reservation logic remains the same
        return User::reserveBook(books, bookId);
    }
};

// Library class
class Library {
private:
    map<int, pair<string, string>> users; // id -> {name, role}
    const string BOOKS_FILE = "data/library_books.csv";
    const string USERS_FILE = "data/library_users.csv";
    const string TRANSACTIONS_FILE = "data/library_transactions.csv";
    const string HISTORY_FILE = "data/library_history.csv";
    const string RESERVATIONS_FILE = "data/library_reservations.csv";
    const string REPORT_FILE = "data/library_report.csv";

    void saveTransactions() const {
        ofstream file(TRANSACTIONS_FILE);  // Removed ios::trunc
        file << "ISBN,UserID,DueDate\n";
        
        // Save student transactions
        for (const auto& student : studentAccounts) {
            for (const auto& book : student.second->getAccount()->borrowedBooks) {
                file << book.first << "," // ISBN
                     << student.first << "," // UserID
                     << book.second << "\n"; // DueDate
            }
        }
        
        // Save faculty transactions
        for (const auto& faculty : facultyAccounts) {
            for (const auto& book : faculty.second->getAccount()->borrowedBooks) {
                file << book.first << "," // ISBN
                     << faculty.first << "," // UserID
                     << book.second << "\n"; // DueDate
            }
        }
        
        file.close();
    }

    void saveBorrowHistory() const {
        ofstream file(HISTORY_FILE, ios::trunc);  // Open in truncate mode
        file << "ISBN,UserID,BorrowDate\n";
        for (const auto& book : books) {
            for (const auto& record : book.borrowHistory) {
                file << book.ISBN << ","
                     << record.first << "," // userID
                     << record.second << "\n"; // borrow date
            }
        }
        file.close();
    }

    void saveReservations() const {
        ofstream file(RESERVATIONS_FILE, ios::trunc);
        file << "BookID,UserIDs\n";
        map<string, vector<int>> reservationsByBookId;
        
        // Group reservations by book ID
        for (const auto& book : books) {
            if (!book.reservationQueue.empty()) {
                auto& queue = reservationsByBookId[book.bookId];
                queue.insert(queue.end(), book.reservationQueue.begin(), book.reservationQueue.end());
            }
        }
        
        // Save unique reservations for each book ID
        for (const auto& pair : reservationsByBookId) {
            file << pair.first;
            for (int userId : pair.second) {
                file << "," << userId;
            }
            file << "\n";
        }
        file.close();
    }

    void loadTransactions() {
        ifstream file(TRANSACTIONS_FILE);
        string line;
        // Skip header
        getline(file, line);
        while (getline(file, line)) {
            stringstream ss(line);
            string isbn, userId;
            time_t dueDate;
            
            getline(ss, isbn, ',');
            getline(ss, userId, ',');
            ss >> dueDate;
            
            // Find the book and update its status
        for (auto& book : books) {
                if (book.ISBN == isbn) {
                book.status = BookStatus::Borrowed;
                    book.dueDate = dueDate;
                    // Check if the book is overdue
                    if (time(0) > dueDate) {
                        cout << "Note: Book " << book.title << " (ISBN: " << book.ISBN << ") is overdue.\n";
                    }
                    break;
                }
            }
        }
        file.close();
    }

    void loadBorrowHistory() {
        ifstream file(HISTORY_FILE);
        string line;
        // Skip header
        getline(file, line);
        while (getline(file, line)) {
            stringstream ss(line);
            string isbn, userId;
            time_t borrowDate;
            
            getline(ss, isbn, ',');
            getline(ss, userId, ',');
            ss >> borrowDate;
            
        for (auto& book : books) {
            if (book.ISBN == isbn) {
                    book.borrowHistory.push_back({userId, borrowDate});
                    break;
                }
            }
        }
        file.close();
    }

    void loadReservations() {
        ifstream file(RESERVATIONS_FILE);
        string line;
        // Skip header
        getline(file, line);
        
        map<string, vector<int>> reservationsByBookId;
        
        while (getline(file, line)) {
            stringstream ss(line);
            string bookId;
            getline(ss, bookId, ',');
            
            vector<int> userIds;
            int userId;
            while (ss >> userId) {
                userIds.push_back(userId);
                ss.ignore(); // Skip comma
            }
            
            // Apply reservations to all copies of the book
            for (auto& book : books) {
                if (book.bookId == bookId) {
                    book.reservationQueue = userIds;
                }
            }
        }
        file.close();
    }

    public:
        vector<Book> books;
    Library() {
        loadFromFile(); // Only load existing files
    }
    void addBook(string t, string a, string p, int y, string i, string bid, string c = "General") {
        books.emplace_back(t, a, p, y, i, bid, c);
    }
    void addUser(int id, string name, string role) {
        // Check if user already exists
        auto it = users.find(id);
        if (it != users.end()) {
            // If user exists with different role, don't allow
            if (it->second.second != role) {
                cout << "Error: User ID " << id << " already exists with a different role.\n";
                return;
            }
            // If user exists with same role, just return
            return;
        }
        // Add new user only if they don't exist
        users[id] = {name, role};
        
        // Save only the new user to the file (append mode)
        ofstream userFile(USERS_FILE, ios::app);
        userFile << id << "," << name << "," << role << "\n";
        userFile.close();
    }
    bool isValidUser(int id, string role) const {
        auto it = users.find(id);
        return it != users.end() && it->second.second == role;
    }
    vector<pair<Book*, int>> searchBooks(const string& query, const string& searchBy = "title") {
        map<string, pair<Book*, int>> results;
        string lowerQuery = query;
        transform(lowerQuery.begin(), lowerQuery.end(), lowerQuery.begin(),
                  [](unsigned char c) { return tolower(c); });
    
        for (auto& book : books) {
            string value;
            if (searchBy == "title") value = book.title;
            else if (searchBy == "author") value = book.author;
            else if (searchBy == "category") value = book.category;
            else if (searchBy == "isbn") value = book.ISBN;
            else if (searchBy == "bookid") value = book.bookId;
    
            transform(value.begin(), value.end(), value.begin(),
                      [](unsigned char c) { return tolower(c); });
    
            if (value.find(lowerQuery) != string::npos) {
                auto it = results.find(book.bookId);
                if (it == results.end()) {
                    results.emplace(book.bookId, make_pair(&book, 1));
                } else {
                    it->second.second++;
                }
            }
        }

        vector<pair<Book*, int>> groupedResults;
        for (const auto& pair : results) {
            groupedResults.push_back(pair.second);
        }
        return groupedResults;
    }
    
    void displayBooks(const vector<pair<Book*, int>>& books) const {
        if (books.empty()) {
            cout << "No books found.\n";
            return;
        }
        
        cout << "\nFound " << books.size() << " unique books:\n";
        cout << string(150, '-') << "\n";
        cout << left << setw(30) << "Title" 
             << setw(20) << "Author"
             << setw(15) << "Book ID"
             << setw(10) << "Copies"
             << setw(20) << "Available"
             << setw(15) << "Reserved"
             << setw(40) << "Status/Due Date" << "\n";
        cout << string(150, '-') << "\n";
        
        for (const auto& pair : books) {
            Book* book = pair.first;
            int totalCopies = pair.second;
            int availableCopies = 0;
            int reservedCopies = 0;
            string statusInfo;
            
            // Count available and reserved copies
            for (const auto& copy : getAllCopies(book->bookId)) {
                if (copy->status == BookStatus::Available) availableCopies++;
                if (copy->status == BookStatus::Reserved) reservedCopies++;
                
                // Get status info for borrowed copies
                if (copy->status == BookStatus::Borrowed) {
                    string dueDate = copy->getDueDateString();
                    int reserveCount = copy->reservationQueue.size();
                    if (!statusInfo.empty()) statusInfo += "; ";
                    statusInfo += "Due: " + dueDate;
                    if (reserveCount > 0) {
                        statusInfo += " (" + to_string(reserveCount) + " in queue)";
                    }
                }
            }

            cout << left << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
                 << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
                 << setw(15) << book->bookId
                 << setw(10) << totalCopies
                 << setw(20) << availableCopies
                 << setw(15) << reservedCopies
                 << setw(40) << (statusInfo.empty() ? "All Available" : statusInfo) << "\n";
        }
        cout << string(150, '-') << "\n";
    }
    void saveToFile() {
        // Save books
        ofstream bookFile(BOOKS_FILE, ios::trunc);  // Open in truncate mode
        bookFile << "Title,Author,Publisher,Year,ISBN,BookID,Category,Status,DueDate,ReservationCount\n";
        for (const auto& book : books) {
            int status = static_cast<int>(book.status);
            // If book is borrowed and has reservations, use a special status code (3)
            if (book.status == BookStatus::Borrowed && !book.reservationQueue.empty()) {
                status = 3; // 3 represents "Borrowed and Reserved"
            }
            bookFile << book.title << "," 
                    << book.author << "," 
                    << book.publisher << ","
                    << book.year << "," 
                    << book.ISBN << "," 
                    << book.bookId << ","
                    << book.category << ","
                    << status << "," 
                    << book.dueDate << ","
                    << book.reservationQueue.size() << "\n";
        }
        bookFile.close();

        // Save users
        ofstream userFile(USERS_FILE, ios::trunc);  // Open in truncate mode
        userFile << "ID,Name,Role\n";
        for (const auto& user : users) {
            userFile << user.first << "," // id
                    << user.second.first << "," // name
                    << user.second.second << "\n"; // role
        }
        userFile.close();

        // Save current transactions
        saveTransactions();

        // Save borrowing history
        saveBorrowHistory();

        // Save reservations
        saveReservations();
    }
    void loadFromFile() {
        books.clear();
        users.clear();

        // Load books only if file exists and is not empty
        ifstream bookFile(BOOKS_FILE);
        if (bookFile.is_open()) {
            string line;
            // Skip header
            getline(bookFile, line);
            if (line.empty()) {
                bookFile.close();
                return; // Exit if file is empty
            }
            while (getline(bookFile, line)) {
                if (line.empty()) continue; // Skip empty lines
                stringstream ss(line);
                string title, author, publisher, isbn, bookId, category;
                int year, status, reservationCount;
                time_t dueDate;
                
                getline(ss, title, ',');
                getline(ss, author, ',');
                getline(ss, publisher, ',');
                ss >> year;
                ss.ignore();
                getline(ss, isbn, ',');
                getline(ss, bookId, ',');
                getline(ss, category, ',');
                ss >> status;
                ss.ignore();
                ss >> dueDate;
                ss.ignore();
                ss >> reservationCount;
                
                if (!title.empty() && !isbn.empty()) { // Only add if we have valid data
                    addBook(title, author, publisher, year, isbn, bookId, category);
                    // Handle special status code 3 (Borrowed and Reserved)
                    if (status == 3) {
                        books.back().status = BookStatus::Borrowed;
                    } else {
                        books.back().status = static_cast<BookStatus>(status);
                    }
                    books.back().dueDate = dueDate;
                }
            }
            bookFile.close();
        }

        // Load users
        ifstream userFile(USERS_FILE);
        if (userFile.is_open()) {
            string line;
            // Skip header
            getline(userFile, line);
            while (getline(userFile, line)) {
                stringstream ss(line);
                int id;
                string name, role;
                
                ss >> id;
                ss.ignore();
                getline(ss, name, ',');
                getline(ss, role);
                
                users[id] = {name, role};
            }
            userFile.close();
        }

        // Load transactions and history if files exist
        if (ifstream(TRANSACTIONS_FILE)) {
            loadTransactions();
        }
        if (ifstream(HISTORY_FILE)) {
            loadBorrowHistory();
        }
        if (ifstream(RESERVATIONS_FILE)) {
            loadReservations();
        }

        // After loading all data, restore user accounts
        restoreUserAccounts();
    }

    // New method to restore user accounts from history and reservations
    void restoreUserAccounts() {
        // First, clear any existing accounts
        for (auto& pair : studentAccounts) {
            delete pair.second;
        }
        studentAccounts.clear();

        for (auto& pair : facultyAccounts) {
            delete pair.second;
        }
        facultyAccounts.clear();

        // Create accounts for all users
        for (const auto& user : users) {
            int userId = user.first;
            const string& name = user.second.first;
            const string& role = user.second.second;

            if (role == "Student") {
                studentAccounts[userId] = new Student(name, userId);
            } else if (role == "Faculty") {
                facultyAccounts[userId] = new Faculty(name, userId);
            }
        }

        // First load borrow history to get original borrow times
        map<pair<string, int>, time_t> borrowTimes; // (ISBN, userID) -> borrowTime
        ifstream histFile(HISTORY_FILE);
        if (histFile.is_open()) {
            string line;
            getline(histFile, line); // Skip header
            while (getline(histFile, line)) {
                stringstream ss(line);
                string isbn, userId;
                time_t borrowTime;
                
                getline(ss, isbn, ',');
                getline(ss, userId, ',');
                ss >> borrowTime;
                
                try {
                    int id = stoi(userId);
                    borrowTimes[{isbn, id}] = borrowTime;
                } catch (const std::exception& e) {
                    cout << "Error processing user ID in history file: " << e.what() << "\n";
                }
            }
            histFile.close();
        }

        // Now restore borrowed books with original borrow times
        ifstream transFile(TRANSACTIONS_FILE);
        if (transFile.is_open()) {
            string line;
            getline(transFile, line); // Skip header
            while (getline(transFile, line)) {
                stringstream ss(line);
                string isbn, userId;
                time_t dueDate;
                
                getline(ss, isbn, ',');
                getline(ss, userId, ',');
                ss >> dueDate;

                try {
                    int id = stoi(userId);
                    Account* account = nullptr;
                    
                    if (studentAccounts.find(id) != studentAccounts.end()) {
                        account = studentAccounts[id]->getAccount();
                    } else if (facultyAccounts.find(id) != facultyAccounts.end()) {
                        account = facultyAccounts[id]->getAccount();
                    }

                    if (account) {
                        // Get original borrow time if available
                        time_t borrowTime = borrowTimes[{isbn, id}];
                        account->addBook(isbn, dueDate, borrowTime);
                        
                        // Calculate fine immediately for overdue books
                        time_t currentTime = time(0);
                        if (currentTime > dueDate) {
                            int overdueMinutes = (currentTime - dueDate) / 60;
                            account->fine += overdueMinutes * 10; // 10 rupees per minute
                        }
                        account->isBlocked = (account->fine > 500);
                    }
                } catch (const std::exception& e) {
                    cout << "Error processing user ID in transactions file: " << e.what() << "\n";
                }
            }
            transFile.close();
        }

        // Restore reservations
        ifstream resFile(RESERVATIONS_FILE);
        if (resFile.is_open()) {
            string line;
            getline(resFile, line); // Skip header
            while (getline(resFile, line)) {
                stringstream ss(line);
                string bookId;
                getline(ss, bookId, ',');

                int userId;
                while (ss >> userId) {
                    Account* account = nullptr;
                    if (studentAccounts.find(userId) != studentAccounts.end()) {
                        account = studentAccounts[userId]->getAccount();
                    } else if (facultyAccounts.find(userId) != facultyAccounts.end()) {
                        account = facultyAccounts[userId]->getAccount();
                    }
                    
                    if (account) {
                        account->addReservation(bookId);
                    }
                    ss.ignore(); // Skip comma
                }
            }
            resFile.close();
        }
    }

    void generateReport(const string& filename = "data/library_report.csv") const {
        ofstream report(filename, ios::trunc);
        
        // Header
        report << "Category,Value\n";
        
        // Book Statistics
        map<string, int> bookCopies; // bookId -> count
        map<string, int> availableCopies; // bookId -> count
        map<string, int> borrowedCopies; // bookId -> count
        map<string, int> reservedCopies; // bookId -> count
        map<string, int> categoryCount;
        
        for (const auto& book : books) {
            bookCopies[book.bookId]++;
            switch(book.status) {
                case BookStatus::Available: availableCopies[book.bookId]++; break;
                case BookStatus::Borrowed: borrowedCopies[book.bookId]++; break;
                case BookStatus::Reserved: reservedCopies[book.bookId]++; break;
            }
            categoryCount[book.category]++;
        }
        
        report << "Total Unique Books," << bookCopies.size() << "\n";
        report << "Total Book Copies," << books.size() << "\n";
        
        int totalAvailable = 0, totalBorrowed = 0, totalReserved = 0;
        for (const auto& pair : bookCopies) {
            const string& bookId = pair.first;
            int count = pair.second;
            totalAvailable += availableCopies[bookId];
            totalBorrowed += borrowedCopies[bookId];
            totalReserved += reservedCopies[bookId];
        }
        
        report << "Available Copies," << totalAvailable << "\n";
        report << "Borrowed Copies," << totalBorrowed << "\n";
        report << "Reserved Copies," << totalReserved << "\n\n";
        
        // Category Statistics
        report << "Category Statistics\n";
        for (const auto& cat : categoryCount) {
            report << cat.first << "," << cat.second << "\n";
        }
        
        // User Statistics
        report << "\nUser Statistics\n";
        map<string, int> userTypeCount;
        for (const auto& user : users) {
            userTypeCount[user.second.second]++;
        }
        
        for (const auto& type : userTypeCount) {
            report << type.first << "s," << type.second << "\n";
        }
        
        report.close();
    }
    const vector<Book>& getAllBooks() const { return books; }
    vector<Book>& getBooks() { return books; }
    void notifyNextInQueue(const string& bookId) {
        vector<Book*> copies = getAllCopies(bookId);
        if (copies.empty()) return;

        // Find the copy with the shortest reservation queue
        Book* bookWithReservations = nullptr;
        size_t minQueueSize = SIZE_MAX;

        for (auto* copy : copies) {
            if (!copy->reservationQueue.empty() && copy->reservationQueue.size() < minQueueSize) {
                minQueueSize = copy->reservationQueue.size();
                bookWithReservations = copy;
            }
        }

        if (bookWithReservations && !bookWithReservations->reservationQueue.empty()) {
            int nextUserId = bookWithReservations->reservationQueue.front();
            auto userIt = users.find(nextUserId);
            if (userIt != users.end()) {
                // Change status of an available copy to Reserved
                for (auto* copy : copies) {
                    if (copy->status == BookStatus::Available) {
                        copy->status = BookStatus::Reserved;
                        cout << "\nNotification: The book '" << copy->title 
                             << "' (Book ID: " << copy->bookId << ") is now available for user " 
                             << userIt->second.first << " (ID: " << nextUserId << ")\n";
                        break;
                    }
                }
            }
        }
    }
    bool isUserNextInQueue(const string& bookId, int userId) const {
        for (const auto& book : books) {
            if (book.bookId == bookId && !book.reservationQueue.empty()) {
                return book.reservationQueue.front() == userId;
            }
        }
        return false;
    }
    void updateBookStatusAfterBorrow(Book& book) {
        if (!book.reservationQueue.empty()) {
            book.status = BookStatus::Borrowed;
            book.reservationQueue.erase(book.reservationQueue.begin());
            if (!book.reservationQueue.empty()) {
                // If there are still people in queue, mark as "Borrowed and Reserved"
                book.status = static_cast<BookStatus>(3); // Special status for "Borrowed and Reserved"
            }
        }
    }
    void updateBookStatusAfterReturn(Book& book) {
        if (!book.reservationQueue.empty()) {
            // If there are people in queue, mark as "Reserved" for next person
            book.status = BookStatus::Reserved;
        } else {
            // If no one is in queue, mark as "Available"
                book.status = BookStatus::Available;
        }
    }
    string getStatusString(const Book& book) const {
        if (book.status == BookStatus::Borrowed && !book.reservationQueue.empty()) {
            return "Borrowed & Reserved";
        }
        switch(book.status) {
            case BookStatus::Available: return "Available";
            case BookStatus::Borrowed: return "Borrowed";
            case BookStatus::Reserved: return "Reserved";
            default: return "Unknown";
        }
    }
    vector<Book*> getAvailableCopies(const string& bookId) const {
        vector<Book*> copies;
        for (auto& book : books) {
            if (book.bookId == bookId && book.status == BookStatus::Available) {
                copies.push_back(const_cast<Book*>(&book));
            }
        }
        return copies;
    }
    vector<Book*> getAllCopies(const string& bookId) const {
        vector<Book*> copies;
        for (auto& book : books) {
            if (book.bookId == bookId) {
                copies.push_back(const_cast<Book*>(&book));
            }
        }
        return copies;
    }
    void checkReservedBooksForUser(int userId, const string& userName) {
        vector<pair<Book*, string>> availableReservedBooks;
        
        // Check all books for available reservations for this user
        for (auto& book : books) {
            if (book.status == BookStatus::Reserved && !book.reservationQueue.empty()) {
                if (book.reservationQueue.front() == userId) {
                    availableReservedBooks.push_back({&book, book.bookId});
                }
            }
        }
        
        if (!availableReservedBooks.empty()) {
            cout << "\n=== Notification: Reserved Books Available ===\n";
            cout << "Welcome " << userName << "! The following reserved books are available for you to borrow:\n";
            cout << string(100, '-') << "\n";
            cout << left << setw(5) << "No."
                 << setw(30) << "Title"
                 << setw(20) << "Author"
                 << setw(15) << "Book ID" << "\n";
            cout << string(100, '-') << "\n";
            
            int index = 1;
            for (const auto& pair : availableReservedBooks) {
                Book* book = pair.first;
                cout << left << setw(5) << index
                     << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
                     << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
                     << setw(15) << book->bookId << "\n";
                index++;
            }
            cout << string(100, '-') << "\n";
            cout << "Please go to the Borrow Book menu option to borrow your reserved books.\n\n";
        }
    }
    ~Library() {
        // Don't save in destructor since we already save before cleanup
        // This prevents saving with empty accounts
    }
};

// Now define Librarian class after Library
class Librarian : public User {
public:
    Librarian(string n, int i) : User(n, i) {}
    void borrowBook(vector<Book>& books, Library& library) override {
        cout << "Librarians cannot borrow books.\n";
    }
    void returnBook(vector<Book>& books, Library& library) override {
        cout << "Librarians do not return books.\n";
    }
    void addBook(vector<Book>& books, string t, string a, string p, int y, string i, string bid, string c = "General") {
        // Check if ISBN already exists
        for (const auto& book : books) {
            if (book.ISBN == i) {
                cout << "Error: Book with ISBN " << i << " already exists.\n";
                return;
            }
        }
        books.emplace_back(t, a, p, y, i, bid, c);
        cout << "Book added: " << t << " (ISBN: " << i << ", Book ID: " << bid << ")\n";
    }
    void removeBook(vector<Book>& books, string isbn) {
        auto it = find_if(books.begin(), books.end(), 
                         [&](const Book& book) { return book.ISBN == isbn; });
        if (it != books.end()) {
            if (it->status == BookStatus::Borrowed) {
                cout << "Cannot remove book: Book is currently borrowed.\n";
                return;
            }
            books.erase(it);
        cout << "Book removed: " << isbn << "\n";
        } else {
            cout << "Book not found.\n";
    }
    }
    void updateBook(vector<Book>& books, string isbn) {
        for (auto& book : books) {
            if (book.ISBN == isbn) {
                int choice;
                cout << "\nWhat would you like to update?";
                cout << "\n1. Title";
                cout << "\n2. Author";
                cout << "\n3. Publisher";
                cout << "\n4. Year";
                cout << "\n5. Category";
                cout << "\n6. Cancel";
                cout << "\nEnter your choice: ";
                cin >> choice;
                cin.ignore();

                switch(choice) {
                    case 1: {
                        cout << "Enter new title: ";
                        getline(cin, book.title);
                        break;
                    }
                    case 2: {
                        cout << "Enter new author: ";
                        getline(cin, book.author);
                        break;
                    }
                    case 3: {
                        cout << "Enter new publisher: ";
                        getline(cin, book.publisher);
                        break;
                    }
                    case 4: {
                        cout << "Enter new year: ";
                        cin >> book.year;
                        break;
                    }
                    case 5: {
                        cout << "Enter new category: ";
                        getline(cin, book.category);
                        break;
                    }
                    case 6:
                        return;
                    default:
                        cout << "Invalid choice.\n";
                        return;
                }
                cout << "Book updated successfully.\n";
                return;
            }
        }
        cout << "Book not found.\n";
    }
    void displayAllBooks(const Library& library) {
        vector<pair<Book*, int>> allBooks;
        map<string, pair<Book*, int>> bookGroups;

        // Group books by bookId
        const vector<Book>& books = library.getAllBooks();
        for (const auto& book : books) {
            auto it = bookGroups.find(book.bookId);
            if (it == bookGroups.end()) {
                bookGroups.emplace(book.bookId, make_pair(const_cast<Book*>(&book), 1));
            } else {
                it->second.second++;
            }
        }

        // Convert map to vector
        for (const auto& pair : bookGroups) {
            allBooks.push_back(pair.second);
        }

        library.displayBooks(allBooks);
    }
};

// Implementation of Student methods after Library class
void Student::borrowBook(vector<Book>& books, Library& library) {
    account->calculateFine(); // Calculate current fines
    if (account->getFine() > 0) {
        cout << "Cannot borrow books until fine is cleared. Current fine: " << account->getFine() << " rupees.\n";
        return;
    }
    if (account->borrowedBooks.size() >= 3) {
        cout << "Cannot borrow more than 3 books.\n";
        return;
    }
        
    // First check if there are any reserved books for this user
    bool hasReservedBooks = false;
    vector<Book*> reservedBooks;
    for (auto& book : books) {
        if (book.status == BookStatus::Reserved && !book.reservationQueue.empty() && 
            book.reservationQueue.front() == id) {
            hasReservedBooks = true;
            reservedBooks.push_back(&book);
        }
    }

    if (hasReservedBooks) {
        cout << "\nYou have books available from your reservations:\n";
        cout << string(100, '-') << "\n";
        cout << left << setw(5) << "No." 
             << setw(30) << "Title" 
             << setw(20) << "Author" 
             << setw(15) << "Book ID" << "\n";
        cout << string(100, '-') << "\n";

        int index = 1;
        for (auto& book : reservedBooks) {
            cout << left << setw(5) << index
                 << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
                 << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
                 << setw(15) << book->bookId << "\n";
            index++;
        }

        cout << "\nDo you want to borrow a reserved book? (1: Yes, 0: No): ";
        int choice;
        cin >> choice;

        if (choice == 1) {
            cout << "Enter the number of the book you want to borrow (0 to cancel): ";
            cin >> choice;
            if (choice > 0 && choice <= reservedBooks.size()) {
                Book* selectedBook = reservedBooks[choice - 1];
                selectedBook->status = BookStatus::Borrowed;
                selectedBook->dueDate = time(0) + (15 * 60); // 15 minutes
                account->addBook(selectedBook->ISBN, selectedBook->dueDate);
                selectedBook->addToBorrowHistory(to_string(id));
                
                // Remove user from reservation queue
                selectedBook->reservationQueue.erase(selectedBook->reservationQueue.begin());
                account->removeReservation(selectedBook->bookId);
                
                cout << "Borrowed: " << selectedBook->title << "\n";
                cout << "Due Date: " << selectedBook->getDueDateString() << "\n";
                library.saveToFile();
                return;
            }
        }
    }

    // Continue with normal borrowing process
    cout << "\nAvailable Books:\n";
    cout << string(100, '-') << "\n";
    cout << left << setw(5) << "No." 
         << setw(30) << "Title" 
         << setw(20) << "Author"
         << setw(15) << "Book ID"
         << setw(10) << "Copies" << "\n";
    cout << string(100, '-') << "\n";

    // Group available books by bookId
    map<string, pair<Book*, int>> availableBooks;
    for (auto& book : books) {
        if (book.status == BookStatus::Available) {
            auto it = availableBooks.find(book.bookId);
            if (it == availableBooks.end()) {
                availableBooks.emplace(book.bookId, make_pair(&book, 1));
            } else {
                it->second.second++;
            }
        }
    }

    vector<pair<Book*, int>> displayBooks;
    for (const auto& pair : availableBooks) {
        displayBooks.push_back(pair.second);
    }

    if (displayBooks.empty()) {
        cout << "No books available to borrow.\n";
        return;
    }

    int index = 1;
    for (const auto& pair : displayBooks) {
        Book* book = pair.first;
        int copies = pair.second;
        cout << left << setw(5) << index
             << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
             << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
             << setw(15) << book->bookId
             << setw(10) << copies << "\n";
        index++;
    }

    cout << "\nEnter the number of the book you want to borrow (0 to cancel): ";
    int choice;
    cin >> choice;

    if (choice <= 0 || choice > displayBooks.size()) {
        cout << "Borrowing cancelled.\n";
        return;
    }

    // Get the selected book's ID
    string selectedBookId = displayBooks[choice - 1].first->bookId;
    
    // Get all available copies of the selected book
    vector<Book*> availableCopies = library.getAvailableCopies(selectedBookId);
    
    if (!availableCopies.empty()) {
        // Select the first available copy
        Book* selectedBook = availableCopies[0];
        selectedBook->status = BookStatus::Borrowed;
        selectedBook->dueDate = time(0) + (15 * 60); // 15 minutes
        account->addBook(selectedBook->ISBN, selectedBook->dueDate);
        selectedBook->addToBorrowHistory(to_string(id));
        cout << "Borrowed: " << selectedBook->title << " (ISBN: " << selectedBook->ISBN << ")\n";
        cout << "Due Date: " << selectedBook->getDueDateString() << "\n";
        library.saveToFile();
    }
}

void Student::returnBook(vector<Book>& books, Library& library) {
        if (account->borrowedBooks.empty()) {
            cout << "No books to return.\n";
            return;
        }

    cout << "\nYour borrowed books:\n";
    cout << string(100, '-') << "\n";
    cout << left << setw(5) << "No." 
         << setw(30) << "Title" 
         << setw(15) << "ISBN"
         << setw(15) << "Book ID"
         << setw(25) << "Due Date" << "\n";
    cout << string(100, '-') << "\n";

    vector<pair<Book*, time_t>> borrowedBooks;
    int index = 1;
    
    for (const auto& borrowed : account->borrowedBooks) {
        for (auto& book : books) {
            if (book.ISBN == borrowed.first) {
                cout << left << setw(5) << index
                     << setw(30) << (book.title.length() > 27 ? book.title.substr(0, 27) + "..." : book.title)
                     << setw(15) << book.ISBN
                     << setw(15) << book.bookId
                     << setw(25) << book.getDueDateString() << "\n";
                borrowedBooks.push_back({&book, borrowed.second});
                index++;
                break;
            }
        }
    }

    cout << "\nEnter the number of the book you want to return (0 to cancel): ";
    int choice;
    cin >> choice;

    if (choice <= 0 || choice > borrowedBooks.size()) {
        cout << "Return cancelled.\n";
        return;
    }

    Book* selectedBook = borrowedBooks[choice - 1].first;
    account->calculateFine(); // Calculate fines before removing the book
    int currentFine = account->getFine();
    
    account->removeBook(selectedBook->ISBN);
    library.updateBookStatusAfterReturn(*selectedBook);
    selectedBook->dueDate = 0;
    
    cout << "Returned: " << selectedBook->title << " (ISBN: " << selectedBook->ISBN << ")\n";
    if (currentFine > 0) {
        cout << "You have a fine of " << currentFine << " rupees.\n";
    }
    
    library.notifyNextInQueue(selectedBook->ISBN);
    library.saveToFile();
}

// Implementation of Faculty methods
void Faculty::borrowBook(vector<Book>& books, Library& library) {
    if (account->borrowedBooks.size() >= 5) {
        cout << "Cannot borrow more than 5 books.\n";
        return;
    }

    // Check for books overdue by more than 60 minutes
    time_t currentTime = time(0);
    for (const auto& book : account->borrowedBooks) {
        if (currentTime - book.second > 60 * 60) {
            cout << "Cannot borrow new books. You have books overdue by more than 60 minutes.\n";
            return;
        }
    }

    // First check if there are any reserved books for this user
    bool hasReservedBooks = false;
    vector<Book*> reservedBooks;
    for (auto& book : books) {
        if (book.status == BookStatus::Reserved && !book.reservationQueue.empty() && 
            book.reservationQueue.front() == id) {
            hasReservedBooks = true;
            reservedBooks.push_back(&book);
        }
    }

    if (hasReservedBooks) {
        cout << "\nYou have books available from your reservations:\n";
        cout << string(100, '-') << "\n";
        cout << left << setw(5) << "No." 
             << setw(30) << "Title" 
             << setw(20) << "Author" 
             << setw(15) << "Book ID" << "\n";
        cout << string(100, '-') << "\n";

        int index = 1;
        for (auto& book : reservedBooks) {
            cout << left << setw(5) << index
                 << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
                 << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
                 << setw(15) << book->bookId << "\n";
            index++;
        }

        cout << "\nDo you want to borrow a reserved book? (1: Yes, 0: No): ";
        int choice;
        cin >> choice;

        if (choice == 1) {
            cout << "Enter the number of the book you want to borrow (0 to cancel): ";
            cin >> choice;
            if (choice > 0 && choice <= reservedBooks.size()) {
                Book* selectedBook = reservedBooks[choice - 1];
                selectedBook->status = BookStatus::Borrowed;
                selectedBook->dueDate = time(0) + (30 * 60); // 30 minutes for faculty
                account->addBook(selectedBook->ISBN, selectedBook->dueDate);
                selectedBook->addToBorrowHistory(to_string(id));
                
                // Remove user from reservation queue
                selectedBook->reservationQueue.erase(selectedBook->reservationQueue.begin());
                account->removeReservation(selectedBook->bookId);
                
                cout << "Borrowed: " << selectedBook->title << "\n";
                cout << "Due Date: " << selectedBook->getDueDateString() << "\n";
                library.saveToFile();
                return;
            }
        }
    }

    // Continue with normal borrowing process
    cout << "\nAvailable Books:\n";
    cout << string(100, '-') << "\n";
    cout << left << setw(5) << "No." 
         << setw(30) << "Title" 
         << setw(20) << "Author"
         << setw(15) << "Book ID"
         << setw(10) << "Copies" << "\n";
    cout << string(100, '-') << "\n";

    // Group available books by bookId
    map<string, pair<Book*, int>> availableBooks;
    for (auto& book : books) {
        if (book.status == BookStatus::Available) {
            auto it = availableBooks.find(book.bookId);
            if (it == availableBooks.end()) {
                availableBooks.emplace(book.bookId, make_pair(&book, 1));
            } else {
                it->second.second++;
            }
        }
    }

    vector<pair<Book*, int>> displayBooks;
    for (const auto& pair : availableBooks) {
        displayBooks.push_back(pair.second);
    }

    if (displayBooks.empty()) {
        cout << "No books available to borrow.\n";
        return;
    }

    int index = 1;
    for (const auto& pair : displayBooks) {
        Book* book = pair.first;
        int copies = pair.second;
        cout << left << setw(5) << index
             << setw(30) << (book->title.length() > 27 ? book->title.substr(0, 27) + "..." : book->title)
             << setw(20) << (book->author.length() > 17 ? book->author.substr(0, 17) + "..." : book->author)
             << setw(15) << book->bookId
             << setw(10) << copies << "\n";
        index++;
    }

    cout << "\nEnter the number of the book you want to borrow (0 to cancel): ";
    int choice;
    cin >> choice;

    if (choice <= 0 || choice > displayBooks.size()) {
        cout << "Borrowing cancelled.\n";
        return;
    }

    // Get the selected book's ID
    string selectedBookId = displayBooks[choice - 1].first->bookId;
    
    // Get all available copies of the selected book
    vector<Book*> availableCopies = library.getAvailableCopies(selectedBookId);
    
    if (!availableCopies.empty()) {
        // Select the first available copy
        Book* selectedBook = availableCopies[0];
        selectedBook->status = BookStatus::Borrowed;
        selectedBook->dueDate = time(0) + (30 * 60); // 30 minutes for faculty
        account->addBook(selectedBook->ISBN, selectedBook->dueDate);
        selectedBook->addToBorrowHistory(to_string(id));
        cout << "Borrowed: " << selectedBook->title << " (ISBN: " << selectedBook->ISBN << ")\n";
        cout << "Due Date: " << selectedBook->getDueDateString() << "\n";
        library.saveToFile();
    }
}

void Faculty::returnBook(vector<Book>& books, Library& library) {
    if (account->borrowedBooks.empty()) {
        cout << "No books to return.\n";
        return;
    }

    cout << "\nYour borrowed books:\n";
    cout << string(100, '-') << "\n";
    cout << left << setw(5) << "No." 
         << setw(30) << "Title" 
         << setw(15) << "ISBN"
         << setw(15) << "Book ID"
         << setw(25) << "Due Date" << "\n";
    cout << string(100, '-') << "\n";

    vector<pair<Book*, time_t>> borrowedBooks;
    int index = 1;
    
    for (const auto& borrowed : account->borrowedBooks) {
        for (auto& book : books) {
            if (book.ISBN == borrowed.first) {
                cout << left << setw(5) << index
                     << setw(30) << (book.title.length() > 27 ? book.title.substr(0, 27) + "..." : book.title)
                     << setw(15) << book.ISBN
                     << setw(15) << book.bookId
                     << setw(25) << book.getDueDateString() << "\n";
                borrowedBooks.push_back({&book, borrowed.second});
                index++;
                break;
            }
        }
    }

    cout << "\nEnter the number of the book you want to return (0 to cancel): ";
    int choice;
    cin >> choice;

    if (choice <= 0 || choice > borrowedBooks.size()) {
        cout << "Return cancelled.\n";
        return;
    }

    Book* selectedBook = borrowedBooks[choice - 1].first;
    account->removeBook(selectedBook->ISBN);
    library.updateBookStatusAfterReturn(*selectedBook);
    selectedBook->dueDate = 0;
    
    cout << "Returned: " << selectedBook->title << " (ISBN: " << selectedBook->ISBN << ")\n";
    
    library.notifyNextInQueue(selectedBook->ISBN);
    library.saveToFile();
}

int main() {
    Library library;

    // Load existing data
    library.loadFromFile();
    
    int choice, id;
    int role;
    string name;
    
    do {
        cout << "\n=== Library Management System ===";
        cout << "\nChoose your role:";
        cout << "\n1. Student";
        cout << "\n2. Faculty";
        cout << "\n3. Librarian";
        cout << "\n4. Exit";
        cout << "\nEnter your choice: ";
        cin >> role;

        if (role == 4) {
            // Save final state before exiting
            library.saveToFile();
            break;
        }

        if (role >= 1 && role <= 3) {
            cout << "\nEnter your name: ";
            cin.ignore();
            getline(cin, name);
            cout << "Enter your ID: ";
            cin >> id;
            
            // Check for reserved books when student or faculty logs in
            if (role <= 2) {
                library.checkReservedBooksForUser(id, name);
            }
        }

        if (role == 1) {
            // First check if user exists with correct role
            if (!library.isValidUser(id, "Student")) {
                library.addUser(id, name, "Student");
            }
            if (studentAccounts.find(id) == studentAccounts.end()) {
                studentAccounts[id] = new Student(name, id);
            }
            Student& student = *studentAccounts[id];
            do {
                cout << "\n=== Student Menu ===";
            cout << "\n1. View Fine";
            cout << "\n2. Pay Fine";
                cout << "\n3. Search Books";
                cout << "\n4. Borrow Book";
                cout << "\n5. Return Book";
                cout << "\n6. View Borrowing History";
                cout << "\n7. Reserve Book";
                cout << "\n8. Cancel Reservation";
                cout << "\n9. View Reservations";
                cout << "\n10. Exit";
            cout << "\nEnter your choice: ";
            cin >> choice;
                
            switch(choice) {
                case 1:
                    student.viewFine();
                    break;
                case 2:
                    student.payFine();
                    break;
                    case 3: {
                        string query, searchBy;
                        cout << "\nSearch by (title/author/category/isbn): ";
                        cin >> searchBy;
                        cout << "Enter search query: ";
                        cin.ignore();
                        getline(cin, query);
                        auto results = library.searchBooks(query, searchBy);
                        library.displayBooks(results);
                    break;
                    }
                case 4:
                        student.borrowBook(library.books, library);
                    break;
                case 5:
                        student.returnBook(library.books, library);
                        break;
                    case 6:
                        cout << student.getAccount()->getBorrowHistory();
                        break;
                    case 7: {
                        string bookId;
                        cout << "Enter Book ID to reserve: ";
                        cin >> bookId;
                        student.reserveBook(library.books, bookId);
                        library.saveToFile();
                        break;
                    }
                    case 8: {
                        string bookId;
                        cout << "Enter Book ID to cancel reservation: ";
                        cin >> bookId;
                        student.cancelReservation(library.books, bookId);
                        library.saveToFile();
                        break;
                    }
                    case 9:
                        student.viewReservations(library.books);
                        break;
                    case 10:
                        cout << "Returning to main menu.\n";
                    break;
                default:
                    cout << "Invalid choice, try again.\n";
            }
            } while (choice != 10);
        }
        else if (role == 2) {
            // First check if user exists with correct role
            if (!library.isValidUser(id, "Faculty")) {
                library.addUser(id, name, "Faculty");
            }
            if (facultyAccounts.find(id) == facultyAccounts.end()) {
                facultyAccounts[id] = new Faculty(name, id);
            }
            Faculty& faculty = *facultyAccounts[id];
            do {
                cout << "\n=== Faculty Menu ===";
            cout << "\n1. View Fine";
            cout << "\n2. Pay Fine";
                cout << "\n3. Search Books";
                cout << "\n4. Borrow Book";
                cout << "\n5. Return Book";
                cout << "\n6. View Borrowing History";
                cout << "\n7. Reserve Book";
                cout << "\n8. Cancel Reservation";
                cout << "\n9. View Reservations";
                cout << "\n10. Exit";
            cout << "\nEnter your choice: ";
                cin >> choice;
                
            switch(choice) {
                case 1:
                        faculty.viewFine();
                        break;
                    case 2:
                        faculty.payFine();
                        break;
                    case 3: {
                        string query, searchBy;
                        cout << "\nSearch by (title/author/category/isbn): ";
                        cin >> searchBy;
                        cout << "Enter search query: ";
                        cin.ignore();
                        getline(cin, query);
                        auto results = library.searchBooks(query, searchBy);
                        library.displayBooks(results);
                        break;
                    }
                    case 4:
                        faculty.borrowBook(library.books, library);
                        break;
                    case 5:
                        faculty.returnBook(library.books, library);
                        break;
                    case 6:
                        cout << faculty.getAccount()->getBorrowHistory();
                        break;
                    case 7: {
                        string bookId;
                        cout << "Enter Book ID to reserve: ";
                        cin >> bookId;
                        faculty.reserveBook(library.books, bookId);
                        library.saveToFile();
                        break;
                    }
                    case 8: {
                        string bookId;
                        cout << "Enter Book ID to cancel reservation: ";
                        cin >> bookId;
                        faculty.cancelReservation(library.books, bookId);
                        library.saveToFile();
                        break;
                    }
                    case 9:
                        faculty.viewReservations(library.books);
                        break;
                    case 10:
                        cout << "Returning to main menu.\n";
                        break;
                    default:
                        cout << "Invalid choice, try again.\n";
                }
            } while (choice != 10);
        }
        else if (role == 3) {
            // First check if user exists with correct role
            if (!library.isValidUser(id, "Librarian")) {
                library.addUser(id, name, "Librarian");
            }
            Librarian librarian(name, id);
            do {
                cout << "\n=== Librarian Menu ===";
                cout << "\n1. Add Book";
                cout << "\n2. Remove Book";
                cout << "\n3. Update Book";
                cout << "\n4. Search Books";
                cout << "\n5. View All Books";
                cout << "\n6. View Book History";
                cout << "\n7. Generate Library Report";
                cout << "\n8. Exit";
                cout << "\nEnter your choice: ";
                cin >> choice;
                
                switch(choice) {
                    case 1: {
                        string title, author, publisher, isbn, bookId, category;
                        int year;
                        cout << "Enter book title: ";
                        cin.ignore();
                        getline(cin, title);
                        cout << "Enter author: ";
                        getline(cin, author);
                        cout << "Enter publisher: ";
                        getline(cin, publisher);
                        cout << "Enter year: ";
                        cin >> year;
                        cout << "Enter ISBN: ";
                        cin >> isbn;
                        cout << "Enter book ID: ";
                        cin >> bookId;
                        cout << "Enter category: ";
                        cin.ignore();
                        getline(cin, category);
                        librarian.addBook(library.books, title, author, publisher, year, isbn, bookId, category);
                        library.saveToFile();
                        break;
                    }
                    case 2: {
                        string isbn;
                        cout << "Enter ISBN to remove: ";
                        cin >> isbn;
                        librarian.removeBook(library.books, isbn);
                        library.saveToFile();
                        break;
                    }
                    case 3: {
                        string isbn;
                        cout << "Enter ISBN to update: ";
                        cin >> isbn;
                        librarian.updateBook(library.books, isbn);
                        library.saveToFile();
                        break;
                    }
                    case 4: {
                        string query, searchBy;
                        cout << "\nSearch by (title/author/category/isbn): ";
                        cin >> searchBy;
                        cout << "Enter search query: ";
                        cin.ignore();
                        getline(cin, query);
                        auto results = library.searchBooks(query, searchBy);
                        library.displayBooks(results);
                        break;
                    }
                    case 5: {
                        librarian.displayAllBooks(library);
                        break;
                    }
                    case 6: {
                        string isbn;
                        cout << "Enter ISBN to view history: ";
                        cin >> isbn;
                        bool found = false;
                        for (const auto& book : library.books) {
                            if (book.ISBN == isbn) {
                                cout << "\nBorrow History for " << book.title << " (ISBN: " << book.ISBN << "):\n";
                                cout << book.getBorrowHistory();
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            cout << "Book not found.\n";
                        }
                        break;
                    }
                    case 7: {
                        library.generateReport();
                        cout << "Report generated successfully in data/library_report.csv\n";
                        break;
                    }
                    case 8:
                        cout << "Returning to main menu.\n";
                        break;
                    default:
                        cout << "Invalid choice, try again.\n";
                }
            } while (choice != 8);
        }
        else {
            cout << "\nInvalid role choice.\n";
        }
        
        // Save library state after each session
        library.saveToFile();
        
    } while (true);
    
    // Save final state before any cleanup
    library.saveToFile();
    
    // Clean up accounts after saving
    for (const auto& pair : studentAccounts) {
        delete pair.second;
    }
    studentAccounts.clear();
    
    for (const auto& pair : facultyAccounts) {
        delete pair.second;
    }
    facultyAccounts.clear();
    
    return 0;
}
