/*
 ╔══════════════════════════════════════════════════════════╗
 ║        SEAT LOCKING SYSTEM — C++ OOP Mini Project       ║
 ║        Digital Assignment DA2  |  VIT Chennai            ║
 ╠══════════════════════════════════════════════════════════╣
 ║  Classes  : Show, Booking, TheatreSystem                ║
 ║  STL Used : vector, string, map, fstream, sstream       ║
 ║  Features : Movie select, Seat map, Book, Search,       ║
 ║             Cancel, Occupancy report, File persistence  ║
 ╚══════════════════════════════════════════════════════════╝
*/
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <iomanip>
#include <ctime>
using namespace std;

// ═══════════════════════════════════════════════════════
// CLASS 1: Show — manages the 5×10 seat grid
// ═══════════════════════════════════════════════════════
class Show {
private:
    static const int ROWS = 5;
    static const int COLS = 10;
    vector<vector<bool>> seats;        // false=available, true=booked
    string movieName;
    string showtime;

public:
    Show() : seats(ROWS, vector<bool>(COLS, false)), movieName(""), showtime("") {}

    // Setters
    void setMovie(const string& m)    { movieName = m; }
    void setShowtime(const string& s) { showtime  = s; }

    // Getters
    string getMovie()    const { return movieName; }
    string getShowtime() const { return showtime;  }
    int    getTotalSeats()     const { return ROWS * COLS; }
    int    getAvailableSeats() const {
        int cnt = 0;
        for (auto& row : seats) for (bool b : row) if (!b) cnt++;
        return cnt;
    }
    int    getBookedSeats() const { return getTotalSeats() - getAvailableSeats(); }
    double getOccupancy()   const { return (double)getBookedSeats() / getTotalSeats() * 100.0; }

    // Display seat map with cinema-style layout
    void displaySeatMap() const {
        cout << "\n  ╔═══════════ SCREEN ════════════════════════════╗\n\n";
        cout << "       ";
        for (int c = 1; c <= COLS; c++) cout << setw(4) << c;
        cout << "\n  ┌" << string(44,'─') << "┐\n";
        char rowLabel = 'A';
        for (int r = 0; r < ROWS; r++, rowLabel++) {
            string category = (r < 2) ? " [VIP]   " : " [REG]   ";
            cout << "  │ " << rowLabel << category.substr(0,2);
            for (int c = 0; c < COLS; c++)
                cout << setw(4) << (seats[r][c] ? "[X]" : "[ ]");
            cout << "  │\n";
        }
        cout << "  └" << string(44,'─') << "┘\n";
        cout << "  Rows A-B = VIP (Rs.250)  |  Rows C-E = Regular (Rs.150)\n";
        cout << "  [ ] = Available           |  [X] = Booked\n\n";
    }

    bool isValidSeat(int n)     const { return n >= 1 && n <= getTotalSeats(); }
    bool isSeatAvailable(int n) const {
        if (!isValidSeat(n)) return false;
        return !seats[(n-1)/COLS][(n-1)%COLS];
    }
    void bookSeat(int n) {
        if (isValidSeat(n)) seats[(n-1)/COLS][(n-1)%COLS] = true;
    }
    void releaseSeat(int n) {
        if (isValidSeat(n)) seats[(n-1)/COLS][(n-1)%COLS] = false;
    }
    string seatLabel(int n)    const {
        char row = 'A' + (n-1)/COLS;
        return string(1,row) + to_string((n-1)%COLS + 1);
    }
    string seatCategory(int n) const { return (n <= 20) ? "VIP" : "Regular"; }
    int    seatPrice(int n)    const { return (n <= 20) ? 250 : 150; }
};

// ═══════════════════════════════════════════════════════
// CLASS 2: Booking — one customer reservation
// ═══════════════════════════════════════════════════════
class Booking {
private:
    string       bookingID;
    string       customerName;
    string       phoneNumber;
    string       movie;
    string       showtime;
    vector<int>  seatList;     // 1-based seat numbers
    int          totalAmount;
    string       timestamp;
    bool         cancelled;

    static string generateID() {
        static int counter = 1000;
        return "BK" + to_string(counter++);
    }

public:
    // Constructor — new booking
    Booking(const string& name, const string& phone,
            const string& mv,   const string& st,
            const vector<int>& seats, int amount)
        : customerName(name), phoneNumber(phone),
          movie(mv), showtime(st), seatList(seats),
          totalAmount(amount), cancelled(false)
    {
        bookingID = generateID();
        time_t now = time(nullptr);
        char buf[25]; strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", localtime(&now));
        timestamp = string(buf);
    }

    // Constructor — load from file
    Booking(const string& id,   const string& name,  const string& phone,
            const string& mv,   const string& st,    const vector<int>& seats,
            int amount, const string& ts, bool cancel)
        : bookingID(id), customerName(name), phoneNumber(phone),
          movie(mv), showtime(st), seatList(seats),
          totalAmount(amount), timestamp(ts), cancelled(cancel) {}

    // Getters
    string      getID()       const { return bookingID;    }
    string      getName()     const { return customerName; }
    string      getPhone()    const { return phoneNumber;  }
    string      getMovie()    const { return movie;        }
    string      getShowtime() const { return showtime;     }
    vector<int> getSeats()    const { return seatList;     }
    int         getAmount()   const { return totalAmount;  }
    string      getTimestamp()const { return timestamp;    }
    bool        isCancelled() const { return cancelled;    }

    void cancel() { cancelled = true; }

    // CSV serialization for file storage
    string toCSV() const {
        ostringstream ss;
        ss << bookingID << "|" << customerName << "|" << phoneNumber << "|"
           << movie << "|" << showtime << "|";
        for (size_t i = 0; i < seatList.size(); i++) {
            ss << seatList[i];
            if (i+1 < seatList.size()) ss << ",";
        }
        ss << "|" << totalAmount << "|" << timestamp << "|" << (cancelled ? "1" : "0");
        return ss.str();
    }

    // Print formatted receipt
    void printReceipt(const Show& show) const {
        auto pad = [](const string& s, int w) -> string {
            return (s.size() >= (size_t)w) ? s.substr(0,w) : s + string(w-s.size(),' ');
        };
        cout << "\n  ╔══════════════════════════════════════════════╗\n";
        cout << "  ║           BOOKING RECEIPT                    ║\n";
        cout << "  ╠══════════════════════════════════════════════╣\n";
        cout << "  ║  Booking ID  : " << pad(bookingID, 28) << "║\n";
        cout << "  ║  Customer    : " << pad(customerName, 28) << "║\n";
        if (!phoneNumber.empty())
        cout << "  ║  Phone       : " << pad(phoneNumber, 28) << "║\n";
        cout << "  ║  Movie       : " << pad(movie, 28) << "║\n";
        cout << "  ║  Showtime    : " << pad(showtime, 28) << "║\n";
        cout << "  ║  Date/Time   : " << pad(timestamp, 28) << "║\n";
        string seatStr;
        for (int s : seatList) seatStr += show.seatLabel(s)+"("+show.seatCategory(s)+") ";
        cout << "  ║  Seats       : " << pad(seatStr, 28) << "║\n";
        cout << "  ║  Seat Count  : " << pad(to_string(seatList.size()), 28) << "║\n";
        cout << "  ║  Amount (Rs) : " << pad(to_string(totalAmount), 28) << "║\n";
        if (cancelled)
        cout << "  ║  Status      : " << pad("*** CANCELLED ***", 28) << "║\n";
        cout << "  ╚══════════════════════════════════════════════╝\n";
    }
};

// ═══════════════════════════════════════════════════════
// CLASS 3: TheatreSystem — manages all bookings & file I/O
// ═══════════════════════════════════════════════════════
class TheatreSystem {
private:
    Show                 show;
    map<string, Booking> bookings;    // bookingID → Booking
    const string         DATA_FILE = "bookings.txt";

    // Split string by delimiter
    vector<string> split(const string& s, char d) {
        vector<string> out; stringstream ss(s); string t;
        while (getline(ss,t,d)) out.push_back(t);
        return out;
    }

    // Load all bookings from file on startup
    void loadFromFile() {
        ifstream file(DATA_FILE);
        if (!file.is_open()) return;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            vector<string> p = split(line, '|');
            if (p.size() < 9) continue;
            try {
                vector<string> ss2 = split(p[5], ',');
                vector<int> seats;
                for (auto& s : ss2) seats.push_back(stoi(s));
                bool cancelled = (p[8] == "1");
                Booking b(p[0],p[1],p[2],p[3],p[4],seats,stoi(p[6]),p[7],cancelled);
                bookings.emplace(p[0], b);
                if (!cancelled) for (int s : seats) show.bookSeat(s);
            } catch (...) {}
        }
        file.close();
    }

    // Rewrite entire file (used after cancellation)
    void rewriteFile() {
        ofstream file(DATA_FILE, ios::trunc);
        if (!file.is_open()) { cerr << "Error: Cannot write to file.\n"; return; }
        for (auto& [id, b] : bookings) file << b.toCSV() << "\n";
        file.close();
    }

    // Append one new booking to file
    void appendToFile(const Booking& b) {
        ofstream file(DATA_FILE, ios::app);
        if (!file.is_open()) { cerr << "Error: Cannot write to file.\n"; return; }
        file << b.toCSV() << "\n";
        file.close();
    }

    // Movie catalogue
    vector<string> movieTitles = {
        "The Lion Kingdom", "Galactic Odyssey", "Shadow Protocol",
        "Forever & Always", "Dragon Realm",     "LOL: The Comedy",
        "The Last Samurai", "Neon City 2099",   "Jungle Safari",
        "Echoes of Tomorrow"
    };
    vector<string> movieDisplay = {
        " 1. The Lion Kingdom   (Adventure · U )",
        " 2. Galactic Odyssey   (Sci-Fi · UA    )",
        " 3. Shadow Protocol    (Thriller · A   )",
        " 4. Forever & Always   (Romance · U    )",
        " 5. Dragon Realm       (Fantasy · UA   )",
        " 6. LOL: The Comedy    (Comedy · U     )",
        " 7. The Last Samurai   (Action · A     )",
        " 8. Neon City 2099     (Cyberpunk · UA )",
        " 9. Jungle Safari      (Animation · U  )",
        "10. Echoes of Tomorrow (Drama · UA     )"
    };
    vector<string> showtimeTitles = {
        "09:30 AM", "12:00 PM", "03:00 PM", "06:30 PM", "09:15 PM"
    };

public:
    TheatreSystem() { loadFromFile(); }

    // ── Menu 1: View seat map ──────────────────────────
    void viewSeatMap() { show.displaySeatMap(); }

    // ── Menu 2: Select movie & showtime ───────────────
    void selectMovie() {
        cout << "\n  ╔══ NOW SHOWING ══════════════════════════════╗\n";
        for (auto& m : movieDisplay) cout << "  ║  " << m << "\n";
        cout << "  ╚════════════════════════════════════════════╝\n";
        cout << "  Enter choice (1-10): ";
        int mc; cin >> mc;
        if (mc < 1 || mc > (int)movieTitles.size()) { cout << "  Invalid choice.\n"; return; }

        cout << "\n  ╔══ SHOWTIMES ═══════════════════════════════╗\n";
        for (int i = 0; i < (int)showtimeTitles.size(); i++)
            cout << "  ║  " << (i+1) << ". " << showtimeTitles[i] << "\n";
        cout << "  ╚════════════════════════════════════════════╝\n";
        cout << "  Enter choice (1-5): ";
        int sc; cin >> sc;
        if (sc < 1 || sc > (int)showtimeTitles.size()) { cout << "  Invalid choice.\n"; return; }

        show.setMovie(movieTitles[mc-1]);
        show.setShowtime(showtimeTitles[sc-1]);
        cout << "\n  ✓ Selected: " << show.getMovie() << " @ " << show.getShowtime() << "\n";
    }

    // ── Menu 3: Book seats ─────────────────────────────
    void bookSeats() {
        if (show.getMovie().empty()) { cout << "\n  Please select a movie first (Option 2).\n"; return; }
        cout << "\n  ═══ BOOK SEATS ═══════════════════════════════\n";
        cout << "  Movie   : " << show.getMovie() << "\n";
        cout << "  Showtime: " << show.getShowtime() << "\n";
        show.displaySeatMap();

        cout << "  Customer Name : "; cin.ignore();
        string name; getline(cin, name);
        if (name.empty()) { cout << "  Name cannot be empty.\n"; return; }

        cout << "  Phone (optional, Enter to skip): ";
        string phone; getline(cin, phone);

        cout << "  Number of seats to book: ";
        int n; cin >> n;
        if (n < 1 || n > show.getAvailableSeats()) {
            cout << "  Invalid. Available: " << show.getAvailableSeats() << "\n"; return;
        }

        vector<int> chosen; int amount = 0;
        for (int i = 0; i < n; i++) {
            cout << "  Seat " << (i+1) << "/" << n << " (1-50): ";
            int s; cin >> s;
            if (!show.isValidSeat(s)) { cout << "  Seat " << s << " out of range.\n"; return; }
            if (!show.isSeatAvailable(s)) { cout << "  Seat " << s << " already booked.\n"; return; }
            if (find(chosen.begin(), chosen.end(), s) != chosen.end()) { cout << "  Duplicate seat.\n"; return; }
            chosen.push_back(s); amount += show.seatPrice(s);
        }

        cout << "\n  Seats  : ";
        for (int s : chosen) cout << show.seatLabel(s) << "(" << show.seatCategory(s) << ") ";
        cout << "\n  Total  : Rs." << amount;
        cout << "\n  Confirm booking? (y/n): ";
        char ch; cin >> ch;
        if (ch != 'y' && ch != 'Y') { cout << "  Booking cancelled.\n"; return; }

        for (int s : chosen) show.bookSeat(s);
        Booking b(name, phone, show.getMovie(), show.getShowtime(), chosen, amount);
        bookings.emplace(b.getID(), b);
        appendToFile(b);
        cout << "\n  ✓ Booking Confirmed!\n";
        b.printReceipt(show);
    }

    // ── Menu 4: Search booking ─────────────────────────
    void searchBooking() {
        cout << "\n  ═══ SEARCH BOOKING ════\n  Booking ID: ";
        string id; cin >> id;
        auto it = bookings.find(id);
        if (it == bookings.end()) { cout << "  Booking " << id << " not found.\n"; return; }
        it->second.printReceipt(show);
    }

    // ── Menu 5: Cancel booking ─────────────────────────
    void cancelBooking() {
        cout << "\n  ═══ CANCEL BOOKING ════\n  Booking ID: ";
        string id; cin >> id;
        auto it = bookings.find(id);
        if (it == bookings.end()) { cout << "  Booking " << id << " not found.\n"; return; }
        if (it->second.isCancelled()) { cout << "  Already cancelled.\n"; return; }
        it->second.printReceipt(show);
        cout << "  Confirm cancellation? (y/n): ";
        char ch; cin >> ch;
        if (ch != 'y' && ch != 'Y') { cout << "  Aborted.\n"; return; }
        for (int s : it->second.getSeats()) show.releaseSeat(s);
        it->second.cancel();
        rewriteFile();
        cout << "  ✓ Booking " << id << " cancelled. Seats released.\n";
    }

    // ── Menu 6: Occupancy report ───────────────────────
    void showReport() {
        int active = 0, revenue = 0;
        map<string,int> mvRev;
        for (auto& [id, b] : bookings)
            if (!b.isCancelled()) { active++; revenue += b.getAmount(); mvRev[b.getMovie()] += b.getAmount(); }

        cout << "\n  ╔══════════════════════════════════════════════╗\n";
        cout << "  ║           OCCUPANCY REPORT                   ║\n";
        cout << "  ╠══════════════════════════════════════════════╣\n";
        cout << "  ║  Total Seats    : " << setw(26) << show.getTotalSeats()    << " ║\n";
        cout << "  ║  Booked Seats   : " << setw(26) << show.getBookedSeats()   << " ║\n";
        cout << "  ║  Available Seats: " << setw(26) << show.getAvailableSeats()<< " ║\n";
        cout << fixed << setprecision(1);
        cout << "  ║  Occupancy %    : " << setw(25) << show.getOccupancy()     << "% ║\n";
        cout << "  ║  Active Bookings: " << setw(26) << active                  << " ║\n";
        cout << "  ║  Total Revenue  : Rs." << setw(23) << revenue              << " ║\n";
        if (!mvRev.empty()) {
            cout << "  ╠══════════════════════════════════════════════╣\n";
            cout << "  ║  REVENUE BY MOVIE                            ║\n";
            for (auto& [mv, rev] : mvRev)
                cout << "  ║  " << left << setw(22) << mv.substr(0,22) << ": Rs." << right << setw(10) << rev << " ║\n";
        }
        cout << "  ╚══════════════════════════════════════════════╝\n";
    }

    // ── Menu 7: List all bookings ──────────────────────
    void listAll() {
        if (bookings.empty()) { cout << "  No bookings recorded.\n"; return; }
        cout << "\n  ═══ ALL BOOKINGS ══════════════════════════════\n";
        cout << left << setw(8) << "ID" << setw(18) << "Customer" << setw(22) << "Movie"
             << setw(10) << "Time" << setw(8) << "Amount" << "Status\n";
        cout << string(80,'─') << "\n";
        for (auto& [id, b] : bookings) {
            cout << left << setw(8) << b.getID() << setw(18) << b.getName().substr(0,16)
                 << setw(22) << b.getMovie().substr(0,20) << setw(10) << b.getShowtime()
                 << setw(8) << b.getAmount()
                 << (b.isCancelled() ? "[CANCELLED]" : "[ACTIVE]") << "\n";
        }
    }

    // ── Main menu loop ─────────────────────────────────
    void run() {
        cout << "\n  ╔══════════════════════════════════════════════╗\n";
        cout << "  ║       SEAT LOCKING SYSTEM  v1.0              ║\n";
        cout << "  ║       Movie Ticket Booking  |  VIT Chennai   ║\n";
        cout << "  ╚══════════════════════════════════════════════╝\n";

        while (true) {
            cout << "\n  ┌──────────────────────────────────────────────┐\n";
            cout << "  │  1. View Seat Map                            │\n";
            cout << "  │  2. Select Movie & Showtime                  │\n";
            cout << "  │  3. Book Seats                               │\n";
            cout << "  │  4. Search Booking by ID                     │\n";
            cout << "  │  5. Cancel Booking                           │\n";
            cout << "  │  6. Occupancy Report                         │\n";
            cout << "  │  7. List All Bookings                        │\n";
            cout << "  │  0. Exit                                     │\n";
            cout << "  └──────────────────────────────────────────────┘\n";
            if (!show.getMovie().empty())
                cout << "  Selected: " << show.getMovie() << " @ " << show.getShowtime() << "\n";
            cout << "  Choice: ";
            int choice;
            if (!(cin >> choice)) { cin.clear(); cin.ignore(10000,'\n'); cout << "  Enter a number.\n"; continue; }
            switch (choice) {
                case 1: viewSeatMap();    break;
                case 2: selectMovie();    break;
                case 3: bookSeats();      break;
                case 4: searchBooking();  break;
                case 5: cancelBooking();  break;
                case 6: showReport();     break;
                case 7: listAll();        break;
                case 0: cout << "  Thank you! Goodbye.\n"; return;
                default: cout << "  Invalid choice. Try again.\n";
            }
        }
    }
};

int main() {
    TheatreSystem ts;  // OOP object creation in main()
    ts.run();
    return 0;
}
