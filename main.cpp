#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <optional>

const int ROWS = 10;
const int COLS = 4;
const int MAX_ROUTES = 10;
const int MAX_BTNS = 12;
const int PAGE_SIZE = 9;
const int MAX_SEATS_PER_BOOKING = 4;
const std::string ADMIN_USER = "admin";
const std::string ADMIN_PASS = "admin123";

const sf::Color BG(16, 24, 40);
const sf::Color BG2(24, 35, 56);
const sf::Color CARD(34, 47, 69);
const sf::Color CARD_LIGHT(44, 60, 88);
const sf::Color BORDER(58, 74, 102);
const sf::Color TEAL(24, 198, 163);
const sf::Color TEAL_HOVER(52, 222, 187);
const sf::Color SKY(77, 163, 255);
const sf::Color WHITE_TEXT(244, 247, 252);
const sf::Color MUTED(168, 179, 199);
const sf::Color DANGER(255, 91, 101);
const sf::Color WARN(255, 181, 71);
const sf::Color CLEAR(0, 0, 0, 0);
const float PI = 3.14159265f;

const int RT_ROW_Y = 226, RT_PITCH = 30;
const int BK_ROW_Y = 164, BK_PITCH = 36;
const int ED_ROW_Y = 162, ED_PITCH = 28;
const int SEAT_W = 52, SEAT_H = 34, SEAT_Y0 = 172, SEAT_PITCH = 39;
const int STUD_X = 370, STUD_Y = 326;

enum Screen {
    SCREEN_MENU, SCREEN_REGISTER, SCREEN_LOGIN, SCREEN_ROUTES, SCREEN_SEATS,
    SCREEN_TICKET, SCREEN_MYBOOKINGS, SCREEN_ADMIN, SCREEN_EDITOR,
    SCREEN_REPORT, SCREEN_ALLBOOKINGS, SCREEN_COUNT
};

struct Button {
    int x, y, width, height;
    std::string label;
    int style;
    int icon;
    std::string sub;
    float anim;
};

struct TextBox {
    int x, y, width, height;
    std::string text;
    bool isActive;
    bool isPassword;
    int maxLen;
};

struct Route {
    int routeId;
    std::string name;
    std::string departure;
    std::string busNo;
    int capacity;
    int fare;
};

struct Passenger {
    int passengerId;
    std::string name;
    std::string username;
    std::string password;
};

struct Booking {
    int ticketNo;
    int passengerId;
    int routeId;
    std::string seats;
    int numSeats;
    double originalFare;
    double discount;
    double totalFare;
    std::string status;
};

struct AppData {
    Route routes[MAX_ROUTES];
    int routeCount;
    char seats[MAX_ROUTES][ROWS][COLS];

    Passenger* users;
    int userCount;
    int userCap;
    Booking* bookings;
    int bookingCount;
    int bookingCap;
    int nextUserId;
    int nextTicketNo;

    Screen screen;
    int loginMode;
    int currentUser;
    int selectedRoute;
    bool selected[ROWS][COLS];
    int passengerType;
    bool student;
    int lastTicket;
    int selectedBooking;
    int bookPage;
    int editRoute;

    std::string message;
    bool messageIsError;

    Button btns[SCREEN_COUNT][MAX_BTNS];
    int btnCount[SCREEN_COUNT];

    TextBox regName, regUser, regPass;
    TextBox logUser, logPass;
    TextBox edName, edDep, edBus, edCap, edFare;

    sf::Font font;
    sf::Clock clock;
    float fade;
};

std::string money(double value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return std::string(buffer);
}

std::string shorten(const std::string& s, int maxChars) {
    if ((int)s.size() <= maxChars) return s;
    return s.substr(0, maxChars - 2) + "..";
}

bool isDigits(const std::string& s) {
    if (s.empty() || s.size() > 5) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

bool validTime(const std::string& s) {
    if (s.size() != 5 || s[2] != ':') return false;
    if (!isDigits(s.substr(0, 2)) || !isDigits(s.substr(3, 2))) return false;
    int h = std::atoi(s.substr(0, 2).c_str());
    int m = std::atoi(s.substr(3, 2).c_str());
    return (h < 24 && m < 60);
}

int splitLine(const std::string& line, char sep, std::string parts[], int maxParts) {
    int count = 0;
    std::string current = "";
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == sep && count < maxParts - 1) {
            parts[count] = current;
            count++;
            current = "";
        } else if (line[i] != '\r') {
            current += line[i];
        }
    }
    parts[count] = current;
    count++;
    return count;
}

std::string seatLabel(int row, int col) {
    std::string label = "";
    label += (char)('A' + col);
    label += std::to_string(row + 1);
    return label;
}

void showMessage(AppData* app, const std::string& text, bool isError) {
    app->message = text;
    app->messageIsError = isError;
}

void setButton(Button* b, int x, int y, int w, int h, const std::string& label, int style) {
    b->x = x;
    b->y = y;
    b->width = w;
    b->height = h;
    b->label = label;
    b->style = style;
    b->icon = -1;
    b->sub = "";
    b->anim = 0.0f;
}

bool isClicked(const Button* b, int mx, int my) {
    return (mx >= b->x && mx <= b->x + b->width && my >= b->y && my <= b->y + b->height);
}

void setTextBox(TextBox* t, int x, int y, int w, int h, bool isPassword, int maxLen) {
    t->x = x;
    t->y = y;
    t->width = w;
    t->height = h;
    t->text = "";
    t->isActive = false;
    t->isPassword = isPassword;
    t->maxLen = maxLen;
}

void addButton(AppData* app, Screen s, int x, int y, int w, int h, const std::string& label, int style,
               int icon = -1, const std::string& sub = "") {
    int n = app->btnCount[s];
    if (n >= MAX_BTNS) return;
    setButton(&app->btns[s][n], x, y, w, h, label, style);
    app->btns[s][n].icon = icon;
    app->btns[s][n].sub = sub;
    app->btnCount[s] = n + 1;
}

void handleTyping(TextBox* tb, unsigned int code) {
    if (code == 8) {
        if (!tb->text.empty()) tb->text.erase(tb->text.size() - 1);
        return;
    }
    if (code < 32 || code > 126 || code == ',' || code == ';') return;
    if ((int)tb->text.size() >= tb->maxLen) return;
    tb->text += (char)code;
}

int getScreenBoxes(AppData* app, TextBox* list[]) {
    if (app->screen == SCREEN_REGISTER) {
        list[0] = &app->regName;
        list[1] = &app->regUser;
        list[2] = &app->regPass;
        return 3;
    }
    if (app->screen == SCREEN_LOGIN) {
        list[0] = &app->logUser;
        list[1] = &app->logPass;
        return 2;
    }
    if (app->screen == SCREEN_EDITOR) {
        list[0] = &app->edName;
        list[1] = &app->edDep;
        list[2] = &app->edBus;
        list[3] = &app->edCap;
        list[4] = &app->edFare;
        return 5;
    }
    return 0;
}

void clearBoxes(AppData* app) {
    TextBox* all[10] = { &app->regName, &app->regUser, &app->regPass, &app->logUser, &app->logPass,
                         &app->edName, &app->edDep, &app->edBus, &app->edCap, &app->edFare };
    for (int i = 0; i < 10; i++) {
        all[i]->text = "";
        all[i]->isActive = false;
    }
}

void changeScreen(AppData* app, Screen s) {
    app->screen = s;
    app->fade = 0.0f;
    app->message = "";
    app->bookPage = 0;
    app->selectedBooking = -1;
    app->editRoute = -1;
    clearBoxes(app);
}

void clickTextBoxes(TextBox* list[], int n, int mx, int my) {
    for (int i = 0; i < n; i++) {
        TextBox* t = list[i];
        t->isActive = (mx >= t->x && mx <= t->x + t->width && my >= t->y && my <= t->y + t->height);
    }
}

bool growUsers(AppData* app) {
    int newCap = app->userCap * 2;
    Passenger* bigger = new Passenger[newCap];
    if (bigger == nullptr) return false;
    for (int i = 0; i < app->userCount; i++) bigger[i] = app->users[i];
    delete[] app->users;
    app->users = bigger;
    app->userCap = newCap;
    return true;
}

bool growBookings(AppData* app) {
    int newCap = app->bookingCap * 2;
    Booking* bigger = new Booking[newCap];
    if (bigger == nullptr) return false;
    for (int i = 0; i < app->bookingCount; i++) bigger[i] = app->bookings[i];
    delete[] app->bookings;
    app->bookings = bigger;
    app->bookingCap = newCap;
    return true;
}

void freeMemory(AppData* app) {
    delete[] app->users;
    delete[] app->bookings;
    app->users = nullptr;
    app->bookings = nullptr;
}

int findRouteIndex(AppData* app, int routeId) {
    for (int i = 0; i < app->routeCount; i++) {
        if (app->routes[i].routeId == routeId) return i;
    }
    return -1;
}

int findUserByUsername(AppData* app, const std::string& username) {
    for (int i = 0; i < app->userCount; i++) {
        if (app->users[i].username == username) return i;
    }
    return -1;
}

std::string userNameById(AppData* app, int passengerId) {
    for (int i = 0; i < app->userCount; i++) {
        if (app->users[i].passengerId == passengerId) return app->users[i].name;
    }
    return "Unknown";
}

bool isSeatFree(AppData* app, int r, int row, int col) {
    return app->seats[r][row][col] == 'O';
}

int countFree(AppData* app, int r) {
    int n = 0;
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            if (isSeatFree(app, r, row, col)) n++;
    return n;
}

int countSelected(AppData* app) {
    int n = 0;
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            if (app->selected[row][col]) n++;
    return n;
}

void clearSelection(AppData* app) {
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            app->selected[row][col] = false;
}

void initSeatsForRoute(AppData* app, int r) {
    int cap = app->routes[r].capacity;
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            app->seats[r][row][col] = (row * COLS + col < cap) ? 'O' : 'N';
}

void loadRoutes(AppData* app) {
    app->routeCount = 0;
    std::ifstream file("routes.txt");
    if (!file.is_open()) {
        std::cout << "routes.txt not found." << std::endl;
        return;
    }
    std::string line;
    std::string p[6];
    while (std::getline(file, line) && app->routeCount < MAX_ROUTES) {
        if (line.empty()) continue;
        if (splitLine(line, ',', p, 6) < 6) continue;
        Route* r = &app->routes[app->routeCount];
        r->routeId = std::atoi(p[0].c_str());
        r->name = p[1];
        r->departure = p[2];
        r->busNo = p[3];
        r->capacity = std::atoi(p[4].c_str());
        r->fare = std::atoi(p[5].c_str());
        if (r->capacity < 1) r->capacity = 1;
        if (r->capacity > ROWS * COLS) r->capacity = ROWS * COLS;
        initSeatsForRoute(app, app->routeCount);
        app->routeCount++;
    }
    file.close();
}

void saveRoutes(AppData* app) {
    std::ofstream file("routes.txt");
    if (!file.is_open()) return;
    for (int i = 0; i < app->routeCount; i++) {
        Route* r = &app->routes[i];
        file << r->routeId << "," << r->name << "," << r->departure << ","
             << r->busNo << "," << r->capacity << "," << r->fare << "\n";
    }
    file.close();
}

void loadSeats(AppData* app) {
    std::ifstream file("seats.txt");
    if (!file.is_open()) return;
    std::string line;
    std::string p[2];
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (splitLine(line, ',', p, 2) < 2) continue;
        int r = findRouteIndex(app, std::atoi(p[0].c_str()));
        if (r < 0 || (int)p[1].size() != ROWS * COLS) continue;
        for (int i = 0; i < ROWS * COLS; i++) {
            char c = p[1][i];
            if (c == 'O' || c == 'X' || c == 'N') app->seats[r][i / COLS][i % COLS] = c;
        }
    }
    file.close();
}

void saveSeats(AppData* app) {
    std::ofstream file("seats.txt");
    if (!file.is_open()) return;
    for (int r = 0; r < app->routeCount; r++) {
        file << app->routes[r].routeId << ",";
        for (int row = 0; row < ROWS; row++)
            for (int col = 0; col < COLS; col++)
                file << app->seats[r][row][col];
        file << "\n";
    }
    file.close();
}

void loadUsers(AppData* app) {
    std::ifstream file("users.txt");
    if (!file.is_open()) return;
    std::string line;
    std::string p[4];
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (splitLine(line, ',', p, 4) < 4) continue;
        if (app->userCount == app->userCap && !growUsers(app)) break;
        Passenger* u = &app->users[app->userCount];
        u->passengerId = std::atoi(p[0].c_str());
        u->name = p[1];
        u->username = p[2];
        u->password = p[3];
        if (u->passengerId >= app->nextUserId) app->nextUserId = u->passengerId + 1;
        app->userCount++;
    }
    file.close();
}

void saveUsers(AppData* app) {
    std::ofstream file("users.txt");
    if (!file.is_open()) return;
    for (int i = 0; i < app->userCount; i++) {
        Passenger* u = &app->users[i];
        file << u->passengerId << "," << u->name << "," << u->username << "," << u->password << "\n";
    }
    file.close();
}

void loadBookings(AppData* app) {
    std::ifstream file("bookings.txt");
    if (!file.is_open()) return;
    std::string line;
    std::string p[9];
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        int n = splitLine(line, ',', p, 9);
        if (n < 7) continue;
        if (app->bookingCount == app->bookingCap && !growBookings(app)) break;
        Booking* b = &app->bookings[app->bookingCount];
        b->ticketNo = std::atoi(p[0].c_str());
        b->passengerId = std::atoi(p[1].c_str());
        b->routeId = std::atoi(p[2].c_str());
        b->seats = p[3];
        b->numSeats = std::atoi(p[4].c_str());
        b->totalFare = std::atof(p[5].c_str());
        b->status = p[6];
        if (n >= 9) {
            b->originalFare = std::atof(p[7].c_str());
            b->discount = std::atof(p[8].c_str());
        } else {
            b->originalFare = b->totalFare;
            b->discount = 0;
        }
        if (b->ticketNo >= app->nextTicketNo) app->nextTicketNo = b->ticketNo + 1;
        app->bookingCount++;
    }
    file.close();
}

void saveBookings(AppData* app) {
    std::ofstream file("bookings.txt");
    if (!file.is_open()) return;
    for (int i = 0; i < app->bookingCount; i++) {
        Booking* b = &app->bookings[i];
        file << b->ticketNo << "," << b->passengerId << "," << b->routeId << "," << b->seats << ","
             << b->numSeats << "," << money(b->totalFare) << "," << b->status << ","
             << money(b->originalFare) << "," << money(b->discount) << "\n";
    }
    file.close();
}

void loadAll(AppData* app) {
    loadRoutes(app);
    loadSeats(app);
    loadUsers(app);
    loadBookings(app);
}

void saveAll(AppData* app) {
    saveRoutes(app);
    saveSeats(app);
    saveUsers(app);
    saveBookings(app);
}

void calculateFare(const Route* r, int seatCount, bool student,
                   double* original, double* discount, double* total) {
    *original = (double)r->fare * seatCount;
    *discount = student ? (*original * 0.20) : 0.0;
    *total = *original - *discount;
}

void registerPassenger(AppData* app) {
    std::string name = app->regName.text;
    std::string user = app->regUser.text;
    std::string pass = app->regPass.text;
    if (name.empty() || user.empty() || pass.empty()) {
        showMessage(app, "Error: Name, username and password cannot be empty.", true);
        return;
    }
    if (pass.size() < 4) {
        showMessage(app, "Error: Password must have at least 4 characters.", true);
        return;
    }
    if (findUserByUsername(app, user) != -1 || user == ADMIN_USER) {
        showMessage(app, "Error: This username already exists. Choose another one.", true);
        return;
    }
    if (app->userCount == app->userCap && !growUsers(app)) {
        showMessage(app, "Error: Out of memory.", true);
        return;
    }
    Passenger* u = &app->users[app->userCount];
    u->passengerId = app->nextUserId;
    u->name = name;
    u->username = user;
    u->password = pass;
    app->nextUserId++;
    app->userCount++;
    saveUsers(app);
    clearBoxes(app);
    showMessage(app, "Registration successful! Press Back and log in.", false);
}

void doLogin(AppData* app) {
    std::string user = app->logUser.text;
    std::string pass = app->logPass.text;
    if (user.empty() || pass.empty()) {
        showMessage(app, "Error: Username and password cannot be empty.", true);
        return;
    }
    if (app->loginMode == 1) {
        if (user == ADMIN_USER && pass == ADMIN_PASS) {
            app->currentUser = -1;
            changeScreen(app, SCREEN_ADMIN);
            showMessage(app, "Welcome, Administrator.", false);
        } else {
            showMessage(app, "Error: Wrong administrator username or password.", true);
        }
        return;
    }
    int idx = findUserByUsername(app, user);
    if (idx == -1 || app->users[idx].password != pass) {
        showMessage(app, "Error: Wrong username or password. Try again.", true);
        return;
    }
    app->currentUser = idx;
    app->selectedRoute = -1;
    changeScreen(app, SCREEN_ROUTES);
    showMessage(app, "Login successful. Welcome, " + app->users[idx].name + "!", false);
}

void reserveSeats(AppData* app) {
    int r = app->selectedRoute;
    if (r < 0 || app->currentUser < 0) return;
    int n = countSelected(app);
    if (countFree(app, r) == 0) {
        showMessage(app, "Error: Bus is full. Booking is closed.", true);
        return;
    }
    if (n < 1 || n > MAX_SEATS_PER_BOOKING) {
        showMessage(app, "Error: You must select 1 to 4 seats.", true);
        return;
    }
    std::string list = "";
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            if (!app->selected[row][col]) continue;
            if (!isSeatFree(app, r, row, col)) {
                showMessage(app, "Error: Seat " + seatLabel(row, col) + " is already booked.", true);
                return;
            }
            if (row < 2 && app->passengerType == 0) {
                showMessage(app, "Error: Rows 1 and 2 are only for Women/Children.", true);
                return;
            }
            if (!list.empty()) list += ";";
            list += seatLabel(row, col);
        }
    }
    if (app->bookingCount == app->bookingCap && !growBookings(app)) {
        showMessage(app, "Error: Out of memory.", true);
        return;
    }
    Booking* b = &app->bookings[app->bookingCount];
    b->ticketNo = app->nextTicketNo;
    b->passengerId = app->users[app->currentUser].passengerId;
    b->routeId = app->routes[r].routeId;
    b->seats = list;
    b->numSeats = n;
    calculateFare(&app->routes[r], n, app->student, &b->originalFare, &b->discount, &b->totalFare);
    b->status = "Active";
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            if (app->selected[row][col]) app->seats[r][row][col] = 'X';
    app->lastTicket = app->bookingCount;
    app->bookingCount++;
    app->nextTicketNo++;
    saveBookings(app);
    saveSeats(app);
    clearSelection(app);
    int ticket = b->ticketNo;
    changeScreen(app, SCREEN_TICKET);
    showMessage(app, "Booking successful! Your ticket number is " + std::to_string(ticket) + ".", false);
}

void cancelBooking(AppData* app, int idx) {
    if (idx < 0 || idx >= app->bookingCount) {
        showMessage(app, "Error: Select a booking first.", true);
        return;
    }
    Booking* b = &app->bookings[idx];
    if (app->currentUser < 0 || b->passengerId != app->users[app->currentUser].passengerId) {
        showMessage(app, "Error: You can only cancel your own bookings.", true);
        return;
    }
    if (b->status != "Active") {
        showMessage(app, "Error: This booking is already cancelled.", true);
        return;
    }
    int r = findRouteIndex(app, b->routeId);
    if (r >= 0) {
        std::string parts[MAX_SEATS_PER_BOOKING];
        int n = splitLine(b->seats, ';', parts, MAX_SEATS_PER_BOOKING);
        for (int i = 0; i < n; i++) {
            if (parts[i].size() < 2) continue;
            int col = parts[i][0] - 'A';
            int row = std::atoi(parts[i].c_str() + 1) - 1;
            if (row >= 0 && row < ROWS && col >= 0 && col < COLS && app->seats[r][row][col] == 'X')
                app->seats[r][row][col] = 'O';
        }
    }
    b->status = "Cancelled";
    saveBookings(app);
    saveSeats(app);
    double refund = b->totalFare * 0.80;
    double kept = b->totalFare * 0.20;
    showMessage(app, "Ticket " + std::to_string(b->ticketNo) + " cancelled. Refund Rs. " + money(refund) +
                     " (Rs. " + money(kept) + " kept).", false);
}

void saveTicketToFile(AppData* app) {
    if (app->lastTicket < 0 || app->lastTicket >= app->bookingCount) return;
    Booking* b = &app->bookings[app->lastTicket];
    int r = findRouteIndex(app, b->routeId);
    std::string fileName = "ticket_" + std::to_string(b->ticketNo) + ".txt";
    std::ofstream file(fileName);
    if (!file.is_open()) {
        showMessage(app, "Error: Could not create the ticket file.", true);
        return;
    }
    file << "========== METRO BUS TICKET ==========\n";
    file << "Ticket No      : " << b->ticketNo << "\n";
    file << "Passenger      : " << userNameById(app, b->passengerId) << "\n";
    if (r >= 0) {
        file << "Route          : " << app->routes[r].name << "\n";
        file << "Departure      : " << app->routes[r].departure << "\n";
        file << "Bus Number     : " << app->routes[r].busNo << "\n";
    }
    file << "Seats          : " << b->seats << "\n";
    file << "Number of Seats: " << b->numSeats << "\n";
    file << "Original Fare  : Rs. " << money(b->originalFare) << "\n";
    file << "Discount       : Rs. " << money(b->discount) << "\n";
    file << "Final Fare     : Rs. " << money(b->totalFare) << "\n";
    file << "Status         : " << b->status << "\n";
    file << "======================================\n";
    file.close();
    showMessage(app, "Ticket saved to file " + fileName, false);
}

int countListed(AppData* app, bool allView) {
    if (allView) return app->bookingCount;
    if (app->currentUser < 0) return 0;
    int pid = app->users[app->currentUser].passengerId;
    int n = 0;
    for (int i = 0; i < app->bookingCount; i++)
        if (app->bookings[i].passengerId == pid) n++;
    return n;
}

int bookingIndexAt(AppData* app, bool allView, int k) {
    if (k < 0) return -1;
    if (allView) return (k < app->bookingCount) ? k : -1;
    if (app->currentUser < 0) return -1;
    int pid = app->users[app->currentUser].passengerId;
    int seen = 0;
    for (int i = 0; i < app->bookingCount; i++) {
        if (app->bookings[i].passengerId != pid) continue;
        if (seen == k) return i;
        seen++;
    }
    return -1;
}

void calcRouteReport(AppData* app, int routeId, int* active, int* cancelled, double* revenue) {
    *active = 0;
    *cancelled = 0;
    *revenue = 0;
    for (int i = 0; i < app->bookingCount; i++) {
        Booking* b = &app->bookings[i];
        if (b->routeId != routeId) continue;
        if (b->status == "Active") {
            (*active)++;
            *revenue += b->totalFare;
        } else {
            (*cancelled)++;
            *revenue += b->totalFare * 0.20;
        }
    }
}

bool validateRouteInputs(AppData* app, bool needNameBus) {
    if (needNameBus && (app->edName.text.empty() || app->edBus.text.empty())) {
        showMessage(app, "Error: Route name and bus number are required.", true);
        return false;
    }
    if (!validTime(app->edDep.text)) {
        showMessage(app, "Error: Departure must be in HH:MM format (e.g. 08:30).", true);
        return false;
    }
    if (!isDigits(app->edCap.text) || std::atoi(app->edCap.text.c_str()) < 1 ||
        std::atoi(app->edCap.text.c_str()) > ROWS * COLS) {
        showMessage(app, "Error: Capacity must be a number from 1 to 40.", true);
        return false;
    }
    if (!isDigits(app->edFare.text) || std::atoi(app->edFare.text.c_str()) < 1) {
        showMessage(app, "Error: Fare must be a positive number.", true);
        return false;
    }
    return true;
}

bool applyCapacity(AppData* app, int r, int newCap) {
    for (int i = newCap; i < ROWS * COLS; i++)
        if (app->seats[r][i / COLS][i % COLS] == 'X') return false;
    for (int i = 0; i < ROWS * COLS; i++) {
        char* s = &app->seats[r][i / COLS][i % COLS];
        if (i < newCap && *s == 'N') *s = 'O';
        if (i >= newCap) *s = 'N';
    }
    app->routes[r].capacity = newCap;
    return true;
}

void saveRouteChanges(AppData* app) {
    int r = app->editRoute;
    if (r >= 0) {
        if (!validateRouteInputs(app, false)) return;
        int cap = std::atoi(app->edCap.text.c_str());
        if (!applyCapacity(app, r, cap)) {
            showMessage(app, "Error: Cannot reduce capacity, some seats beyond it are booked.", true);
            return;
        }
        app->routes[r].departure = app->edDep.text;
        app->routes[r].fare = std::atoi(app->edFare.text.c_str());
    }
    saveRoutes(app);
    saveSeats(app);
    showMessage(app, "Route changes saved successfully.", false);
}

void addRoute(AppData* app) {
    if (app->routeCount >= MAX_ROUTES) {
        showMessage(app, "Error: Maximum number of routes reached.", true);
        return;
    }
    if (!validateRouteInputs(app, true)) return;
    int maxId = 0;
    for (int i = 0; i < app->routeCount; i++)
        if (app->routes[i].routeId > maxId) maxId = app->routes[i].routeId;
    Route* r = &app->routes[app->routeCount];
    r->routeId = maxId + 1;
    r->name = app->edName.text;
    r->departure = app->edDep.text;
    r->busNo = app->edBus.text;
    r->capacity = std::atoi(app->edCap.text.c_str());
    r->fare = std::atoi(app->edFare.text.c_str());
    initSeatsForRoute(app, app->routeCount);
    app->editRoute = app->routeCount;
    app->routeCount++;
    saveRoutes(app);
    saveSeats(app);
    showMessage(app, "New route added and saved.", false);
}

sf::Color withAlpha(sf::Color c, int a) {
    return sf::Color(c.r, c.g, c.b, (std::uint8_t)a);
}

sf::Color mixColor(sf::Color a, sf::Color b, float t) {
    return sf::Color((std::uint8_t)(a.r + (b.r - a.r) * t),
                     (std::uint8_t)(a.g + (b.g - a.g) * t),
                     (std::uint8_t)(a.b + (b.b - a.b) * t),
                     (std::uint8_t)(a.a + (b.a - a.a) * t));
}

float animTime(AppData* app) {
    return app->clock.getElapsedTime().asSeconds();
}

void drawRect(sf::RenderWindow* win, float x, float y, float w, float h,
              sf::Color fill, sf::Color outline, float thick) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(sf::Vector2f(x, y));
    r.setFillColor(fill);
    r.setOutlineColor(outline);
    r.setOutlineThickness(thick);
    win->draw(r);
}

void drawRoundRect(sf::RenderWindow* win, float x, float y, float w, float h, float radius,
                   sf::Color fill, sf::Color outline, float thick) {
    if (radius > h / 2.0f) radius = h / 2.0f;
    if (radius > w / 2.0f) radius = w / 2.0f;
    const int seg = 6;
    float cx[4] = { x + w - radius, x + w - radius, x + radius, x + radius };
    float cy[4] = { y + radius, y + h - radius, y + h - radius, y + radius };
    float start[4] = { 270.0f, 0.0f, 90.0f, 180.0f };
    sf::ConvexShape shape;
    shape.setPointCount(4 * (seg + 1));
    int n = 0;
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= seg; i++) {
            float a = (start[c] + 90.0f * i / seg) * PI / 180.0f;
            shape.setPoint(n, sf::Vector2f(cx[c] + radius * std::cos(a), cy[c] + radius * std::sin(a)));
            n++;
        }
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thick);
    win->draw(shape);
}

void drawCircle(sf::RenderWindow* win, float cx, float cy, float r,
                sf::Color fill, sf::Color outline, float thick) {
    sf::CircleShape c(r, 40);
    c.setOrigin(sf::Vector2f(r, r));
    c.setPosition(sf::Vector2f(cx, cy));
    c.setFillColor(fill);
    c.setOutlineColor(outline);
    c.setOutlineThickness(thick);
    win->draw(c);
}

void drawEllipse(sf::RenderWindow* win, float cx, float cy, float rx, float ry, sf::Color fill) {
    sf::CircleShape c(1.0f, 48);
    c.setOrigin(sf::Vector2f(1.0f, 1.0f));
    c.setPosition(sf::Vector2f(cx, cy));
    c.setScale(sf::Vector2f(rx, ry));
    c.setFillColor(fill);
    win->draw(c);
}

void drawLine(sf::RenderWindow* win, float x1, float y1, float x2, float y2, float thick, sf::Color color) {
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = std::sqrt(dx * dx + dy * dy);
    sf::RectangleShape r(sf::Vector2f(len, thick));
    r.setOrigin(sf::Vector2f(0.0f, thick / 2.0f));
    r.setPosition(sf::Vector2f(x1, y1));
    r.setRotation(sf::degrees(std::atan2(dy, dx) * 180.0f / PI));
    r.setFillColor(color);
    win->draw(r);
}

void drawGradientV(sf::RenderWindow* win, float x, float y, float w, float h, sf::Color top, sf::Color bottom) {
    sf::Vertex v[4];
    v[0].position = sf::Vector2f(x, y);
    v[0].color = top;
    v[1].position = sf::Vector2f(x + w, y);
    v[1].color = top;
    v[2].position = sf::Vector2f(x, y + h);
    v[2].color = bottom;
    v[3].position = sf::Vector2f(x + w, y + h);
    v[3].color = bottom;
    win->draw(v, 4, sf::PrimitiveType::TriangleStrip);
}

void drawShadow(sf::RenderWindow* win, float x, float y, float w, float h, float radius) {
    for (int i = 0; i < 4; i++) {
        float g = (float)(i * 2);
        drawRoundRect(win, x - g, y + 5 - g, w + 2 * g, h + 2 * g, radius + g,
                      sf::Color(0, 0, 0, 22), CLEAR, 0);
    }
}

void drawCard(sf::RenderWindow* win, float x, float y, float w, float h, float radius) {
    drawShadow(win, x, y, w, h, radius);
    drawRoundRect(win, x, y, w, h, radius, CARD, BORDER, 1.0f);
}

void drawTextEx(sf::RenderWindow* win, sf::Font* font, const std::string& str,
                float x, float y, unsigned int size, sf::Color color, bool bold) {
    sf::Text t(*font, str, size);
    if (bold) t.setStyle(sf::Text::Bold);
    t.setFillColor(color);
    t.setPosition(sf::Vector2f(x, y));
    win->draw(t);
}

void drawText(sf::RenderWindow* win, sf::Font* font, const std::string& str,
              float x, float y, unsigned int size, sf::Color color) {
    drawTextEx(win, font, str, x, y, size, color, false);
}

void drawBoldText(sf::RenderWindow* win, sf::Font* font, const std::string& str,
                  float x, float y, unsigned int size, sf::Color color) {
    drawTextEx(win, font, str, x, y, size, color, true);
}

float textWidth(sf::Font* font, const std::string& str, unsigned int size, bool bold = false) {
    sf::Text t(*font, str, size);
    if (bold) t.setStyle(sf::Text::Bold);
    return t.getLocalBounds().size.x;
}

void drawCenteredText(sf::RenderWindow* win, sf::Font* font, const std::string& str,
                      float x, float y, float w, float h, unsigned int size, sf::Color color, bool bold = false) {
    float tw = textWidth(font, str, size, bold);
    drawTextEx(win, font, str, x + (w - tw) / 2.0f, y + (h - (float)size) / 2.0f - 3.0f, size, color, bold);
}

void drawTextRight(sf::RenderWindow* win, sf::Font* font, const std::string& str,
                   float rightX, float y, unsigned int size, sf::Color color, bool bold = false) {
    drawTextEx(win, font, str, rightX - textWidth(font, str, size, bold), y, size, color, bold);
}

void drawIcon(sf::RenderWindow* win, int kind, float cx, float cy, float s, sf::Color c) {
    if (kind == 0) {
        drawCircle(win, cx, cy - 0.24f * s, 0.26f * s, c, CLEAR, 0);
        drawRoundRect(win, cx - 0.5f * s, cy + 0.08f * s, 1.0f * s, 0.52f * s, 0.24f * s, c, CLEAR, 0);
    } else if (kind == 1) {
        drawRoundRect(win, cx - 0.62f * s, cy - 0.42f * s, 1.24f * s, 0.8f * s, 0.16f * s, c, CLEAR, 0);
        for (int i = 0; i < 3; i++)
            drawRect(win, cx - 0.5f * s + i * 0.34f * s, cy - 0.3f * s, 0.28f * s, 0.26f * s, BG, CLEAR, 0);
        drawCircle(win, cx - 0.34f * s, cy + 0.4f * s, 0.14f * s, BG, c, 1.5f);
        drawCircle(win, cx + 0.34f * s, cy + 0.4f * s, 0.14f * s, BG, c, 1.5f);
    } else if (kind == 2) {
        drawRoundRect(win, cx - 0.62f * s, cy - 0.38f * s, 1.24f * s, 0.76f * s, 0.12f * s, c, CLEAR, 0);
        drawCircle(win, cx - 0.62f * s, cy, 0.12f * s, CARD, CLEAR, 0);
        drawCircle(win, cx + 0.62f * s, cy, 0.12f * s, CARD, CLEAR, 0);
        for (int i = 0; i < 4; i++)
            drawRect(win, cx + 0.08f * s, cy - 0.3f * s + i * 0.18f * s, 0.06f * s, 0.1f * s, CARD, CLEAR, 0);
    } else if (kind == 3) {
        drawRoundRect(win, cx - 0.5f * s, cy + 0.05f * s, 0.26f * s, 0.45f * s, 0.05f * s, c, CLEAR, 0);
        drawRoundRect(win, cx - 0.13f * s, cy - 0.2f * s, 0.26f * s, 0.7f * s, 0.05f * s, c, CLEAR, 0);
        drawRoundRect(win, cx + 0.24f * s, cy - 0.5f * s, 0.26f * s, 1.0f * s, 0.05f * s, c, CLEAR, 0);
    } else if (kind == 4) {
        drawLine(win, cx - 0.5f * s, cy + 0.3f * s, cx + 0.5f * s, cy - 0.3f * s, 2.0f, c);
        drawCircle(win, cx - 0.5f * s, cy + 0.3f * s, 0.15f * s, c, CLEAR, 0);
        drawCircle(win, cx + 0.5f * s, cy - 0.3f * s, 0.15f * s, c, CLEAR, 0);
        drawCircle(win, cx, cy, 0.09f * s, c, CLEAR, 0);
    } else if (kind == 5) {
        drawRoundRect(win, cx - 0.3f * s, cy - 0.5f * s, 0.6f * s, 0.7f * s, 0.14f * s, c, CLEAR, 0);
        drawRoundRect(win, cx - 0.5f * s, cy + 0.1f * s, 1.0f * s, 0.4f * s, 0.12f * s, c, CLEAR, 0);
    } else if (kind == 6) {
        drawRoundRect(win, cx - 0.55f * s, cy - 0.5f * s, 0.6f * s, 1.0f * s, 0.1f * s, CLEAR, c, 2.0f);
        drawLine(win, cx - 0.1f * s, cy, cx + 0.55f * s, cy, 2.0f, c);
        drawLine(win, cx + 0.55f * s, cy, cx + 0.32f * s, cy - 0.2f * s, 2.0f, c);
        drawLine(win, cx + 0.55f * s, cy, cx + 0.32f * s, cy + 0.2f * s, 2.0f, c);
    } else if (kind == 7) {
        drawRoundRect(win, cx - 0.5f * s, cy - 0.08f * s, 1.0f * s, 0.16f * s, 0.05f * s, c, CLEAR, 0);
        drawRoundRect(win, cx - 0.08f * s, cy - 0.5f * s, 0.16f * s, 1.0f * s, 0.05f * s, c, CLEAR, 0);
    } else if (kind == 8) {
        for (int i = 0; i < 3; i++) {
            float yy = cy - 0.4f * s + i * 0.4f * s;
            drawCircle(win, cx - 0.5f * s, yy, 0.09f * s, c, CLEAR, 0);
            drawRoundRect(win, cx - 0.28f * s, yy - 0.06f * s, 0.8f * s, 0.12f * s, 0.05f * s, c, CLEAR, 0);
        }
    } else if (kind == 10) {
        drawCircle(win, cx, cy - 0.18f * s, 0.24f * s, CLEAR, c, 2.0f);
        drawRoundRect(win, cx - 0.4f * s, cy - 0.05f * s, 0.8f * s, 0.55f * s, 0.1f * s, c, CLEAR, 0);
    }
}

void drawIconBadge(sf::RenderWindow* win, int kind, float cx, float cy, float r, sf::Color color) {
    drawCircle(win, cx, cy, r, withAlpha(color, 45), CLEAR, 0);
    drawIcon(win, kind, cx, cy, r * 0.95f, color);
}

void drawBackground(sf::RenderWindow* win) {
    drawGradientV(win, 0, 0, 900, 650, BG, BG2);
}

sf::Color backgroundAt(float y) {
    return mixColor(BG, BG2, y / 650.0f);
}

void drawHeaderBar(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawRect(win, 0, 0, 900, 64, BG2, CLEAR, 0);
    drawRect(win, 0, 63, 900, 1, BORDER, CLEAR, 0);
    drawCircle(win, 44, 32, 21, TEAL, CLEAR, 0);
    drawIcon(win, 1, 44, 32, 17, BG);
    drawBoldText(win, f, "Metro Transit", 76, 12, 19, WHITE_TEXT);
    drawText(win, f, "Seat Reservation System", 76, 36, 13, MUTED);
    bool adminScreen = (app->screen == SCREEN_ADMIN || app->screen == SCREEN_EDITOR ||
                        app->screen == SCREEN_REPORT || app->screen == SCREEN_ALLBOOKINGS);
    std::string who = "";
    if (adminScreen) who = "Administrator";
    else if (app->currentUser >= 0) who = shorten(app->users[app->currentUser].name, 20);
    if (!who.empty()) {
        float w = textWidth(f, who, 15, true) + 60;
        drawRoundRect(win, 860 - w, 14, w, 36, 18, CARD, BORDER, 1);
        drawCircle(win, 860 - w + 20, 32, 13, adminScreen ? WARN : TEAL, CLEAR, 0);
        drawBoldText(win, f, who.substr(0, 1), 860 - w + 15, 21, 15, BG);
        drawBoldText(win, f, who, 860 - w + 40, 22, 15, WHITE_TEXT);
    }
}

void drawShell(sf::RenderWindow* win, AppData* app, const std::string& title, const std::string& subtitle) {
    drawBackground(win);
    drawHeaderBar(win, app);
    drawBoldText(win, &app->font, title, 40, 74, 26, WHITE_TEXT);
    drawText(win, &app->font, subtitle, 40, 106, 14, MUTED);
}

void drawStatCard(sf::RenderWindow* win, sf::Font* f, float x, float y, float w, float h,
                  int icon, sf::Color color, const std::string& value, const std::string& label) {
    bool big = (h > 70);
    drawCard(win, x, y, w, h, 14);
    drawIconBadge(win, icon, x + h / 2.0f, y + h / 2.0f, h * 0.3f, color);
    drawBoldText(win, f, shorten(value, 12), x + h + 2, y + (big ? 14.0f : 6.0f), big ? 26 : 20, WHITE_TEXT);
    drawText(win, f, label, x + h + 2, y + (big ? 50.0f : 32.0f), big ? 14 : 13, MUTED);
}

void drawLegendItem(sf::RenderWindow* win, sf::Font* f, float x, float y, sf::Color color, const std::string& label) {
    drawRoundRect(win, x, y + 2, 16, 16, 5, color, CLEAR, 0);
    drawText(win, f, label, x + 24, y, 14, MUTED);
}

void drawButton(sf::RenderWindow* win, sf::Font* font, const Button* b, int style) {
    float a = b->anim;
    float x = (float)b->x;
    float y = (float)b->y - 2.0f * a;
    float w = (float)b->width;
    float h = (float)b->height;

    if (style == 4 || style == 5) {
        sf::Color accent = (style == 5) ? DANGER : TEAL;
        drawShadow(win, x, y, w, h, 18);
        drawRoundRect(win, x, y, w, h, 18, mixColor(CARD, CARD_LIGHT, a), mixColor(BORDER, accent, a), 1.5f);
        drawIconBadge(win, b->icon, x + 60, y + h / 2.0f, 30, accent);
        drawBoldText(win, font, b->label, x + 110, y + h / 2.0f - 30, 22, WHITE_TEXT);
        drawText(win, font, b->sub, x + 110, y + h / 2.0f + 6, 14, MUTED);
        float ax = x + w - 36 + 6 * a;
        drawLine(win, ax, y + h / 2.0f - 8, ax + 8, y + h / 2.0f, 2.5f, mixColor(MUTED, accent, a));
        drawLine(win, ax + 8, y + h / 2.0f, ax, y + h / 2.0f + 8, 2.5f, mixColor(MUTED, accent, a));
        return;
    }

    sf::Color base = TEAL, hov = TEAL_HOVER, textC = BG, border = TEAL;
    if (style == 1) { base = CARD_LIGHT; hov = sf::Color(62, 82, 116); textC = WHITE_TEXT; border = BORDER; }
    if (style == 2) { base = mixColor(CARD, DANGER, 0.14f); hov = DANGER; textC = mixColor(DANGER, WHITE_TEXT, a); border = DANGER; }
    if (style == 3) { base = SKY; hov = sf::Color(120, 186, 255); textC = BG; border = SKY; }
    drawShadow(win, x, y, w, h, 12);
    drawRoundRect(win, x, y, w, h, 12, mixColor(base, hov, a), border, 1.0f);
    if (b->icon >= 0) {
        drawIcon(win, b->icon, x + 32, y + h / 2.0f, 11, textC);
        drawBoldText(win, font, b->label, x + 58, y + (h - 16.0f) / 2.0f - 3.0f, 16, textC);
    } else {
        drawCenteredText(win, font, b->label, x, y, w, h, 18, textC, true);
    }
}

void drawTextBox(sf::RenderWindow* win, sf::Font* font, const TextBox* tb, bool blink) {
    float x = (float)tb->x;
    float y = (float)tb->y;
    float w = (float)tb->width;
    float h = (float)tb->height;
    drawRoundRect(win, x, y, w, h, 10, BG, tb->isActive ? TEAL : BORDER, tb->isActive ? 2.0f : 1.0f);
    std::string shown = tb->isPassword ? std::string(tb->text.size(), '*') : tb->text;
    while (shown.size() > 1 && textWidth(font, shown, 18) > w - 36) {
        shown.erase(0, 1);
    }
    drawText(win, font, shown, x + 14, y + (h - 22.0f) / 2.0f - 1.0f, 18, WHITE_TEXT);
    if (tb->isActive && blink) {
        float cx = x + 16 + textWidth(font, shown, 18);
        drawRect(win, cx, y + 10, 2, h - 20, TEAL, CLEAR, 0);
    }
}

void drawMessageBar(sf::RenderWindow* win, AppData* app) {
    if (app->message.empty()) return;
    sf::Color c = app->messageIsError ? DANGER : TEAL;
    drawShadow(win, 40, 592, 820, 44, 12);
    drawRoundRect(win, 40, 592, 820, 44, 12, CARD, c, 1.5f);
    drawRoundRect(win, 40, 592, 8, 44, 4, c, CLEAR, 0);
    drawCircle(win, 72, 614, 13, withAlpha(c, 50), CLEAR, 0);
    if (app->messageIsError) {
        drawRect(win, 71, 606, 3, 11, c, CLEAR, 0);
        drawCircle(win, 72.5f, 621, 2, c, CLEAR, 0);
    } else {
        drawLine(win, 66, 614, 70, 618, 3, c);
        drawLine(win, 70, 618, 78, 608, 3, c);
    }
    drawText(win, &app->font, shorten(app->message, 78), 96, 604, 17, WHITE_TEXT);
}

void drawButtonsForScreen(sf::RenderWindow* win, AppData* app) {
    sf::Vector2f m = win->mapPixelToCoords(sf::Mouse::getPosition(*win));
    int s = app->screen;
    for (int i = 0; i < app->btnCount[s]; i++) {
        Button* b = &app->btns[s][i];
        float target = isClicked(b, (int)m.x, (int)m.y) ? 1.0f : 0.0f;
        b->anim += (target - b->anim) * 0.25f;
        int style = b->style;
        if (app->screen == SCREEN_SEATS && i < 2) style = (app->passengerType == i) ? 0 : 1;
        drawButton(win, &app->font, b, style);
    }
}

void drawBoxesForScreen(sf::RenderWindow* win, AppData* app) {
    TextBox* list[5];
    int n = getScreenBoxes(app, list);
    bool blink = ((int)(app->clock.getElapsedTime().asMilliseconds() / 500) % 2) == 0;
    for (int i = 0; i < n; i++) drawTextBox(win, &app->font, list[i], blink);
}

void drawTableHeader(sf::RenderWindow* win, sf::Font* f, float y, float h, const std::string titles[],
                     const float xs[], int n) {
    drawRoundRect(win, 40, y, 820, h, 8, BG2, BORDER, 1);
    for (int i = 0; i < n; i++) drawBoldText(win, f, titles[i], xs[i], y + (h - 13.0f) / 2.0f - 3.0f, 13, MUTED);
}

void drawRow(sf::RenderWindow* win, float y, float h, int index, bool selected) {
    sf::Color c = (index % 2) ? sf::Color(30, 42, 62) : CARD;
    if (selected) c = mixColor(CARD, TEAL, 0.22f);
    drawRoundRect(win, 40, y, 820, h, 8, c, selected ? TEAL : CLEAR, selected ? 1.5f : 0.0f);
}

void drawPill(sf::RenderWindow* win, sf::Font* f, float x, float y, const std::string& str, sf::Color color) {
    float w = textWidth(f, str, 12, true) + 18;
    drawRoundRect(win, x, y, w, 20, 10, withAlpha(color, 45), CLEAR, 0);
    drawBoldText(win, f, str, x + 9, y + 2, 12, color);
}

void drawRouteMap(sf::RenderWindow* win, sf::Font* f, float t, float x0, float x1, float y) {
    for (int k = 0; k <= 60; k++) {
        float u = k / 60.0f;
        drawCircle(win, x0 + u * (x1 - x0), y + std::sin(u * 2.0f * PI) * 14.0f, 2, withAlpha(MUTED, 110), CLEAR, 0);
    }
    std::string names[3] = { "Saddar", "Faizabad", "Pak Secretariat" };
    for (int i = 0; i < 3; i++) {
        float u = i * 0.5f;
        float px = x0 + u * (x1 - x0);
        float py = y + std::sin(u * 2.0f * PI) * 14.0f;
        drawCircle(win, px, py, 8, BG, TEAL, 3);
        float tw = textWidth(f, names[i], 13);
        drawText(win, f, names[i], px - tw / 2.0f, py + 14, 13, MUTED);
    }
    float u = std::fmod(t * 0.12f, 1.0f);
    float mx = x0 + u * (x1 - x0);
    float my = y + std::sin(u * 2.0f * PI) * 14.0f;
    drawCircle(win, mx, my, 11, withAlpha(SKY, 60), CLEAR, 0);
    drawCircle(win, mx, my, 5, SKY, CLEAR, 0);
}

void drawModernBus(sf::RenderWindow* win, sf::Font* f, float x, float y, float s, float t) {
    sf::Color glass(22, 34, 56);
    sf::Color glassEdge(150, 165, 190);
    drawEllipse(win, x + 210 * s, y + 122 * s, 205 * s, 9 * s, sf::Color(0, 0, 0, 90));
    drawRoundRect(win, x, y, 420 * s, 100 * s, 22 * s, sf::Color(232, 239, 250), sf::Color(190, 202, 224), 1.5f);
    drawRoundRect(win, x + 40 * s, y - 9 * s, 250 * s, 14 * s, 7 * s, sf::Color(196, 208, 228), CLEAR, 0);
    drawRect(win, x + 2 * s, y + 58 * s, 416 * s, 18 * s, TEAL, CLEAR, 0);
    drawRoundRect(win, x + 14 * s, y + 78 * s, 392 * s, 4 * s, 2 * s, SKY, CLEAR, 0);
    drawBoldText(win, f, "METRO TRANSIT", x + 40 * s, y + 57 * s, (unsigned int)(13 * s), sf::Color(6, 58, 50));
    for (int i = 0; i < 5; i++) {
        float wx = x + (24 + i * 56) * s;
        float wy = y + 14 * s;
        drawRoundRect(win, wx, wy, 48 * s, 34 * s, 7 * s, glass, glassEdge, 1.5f);
        drawRoundRect(win, wx + 4 * s, wy + 4 * s, 20 * s, 12 * s, 3 * s, sf::Color(255, 255, 255, 30), CLEAR, 0);
    }
    for (int i = 0; i < 2; i++) {
        float dx = x + (314 + i * 20) * s;
        drawRoundRect(win, dx, y + 12 * s, 17 * s, 62 * s, 4 * s, glass, glassEdge, 1.5f);
        drawRect(win, dx + 7 * s, y + 40 * s, 3 * s, 14 * s, sf::Color(120, 135, 160), CLEAR, 0);
    }
    drawRoundRect(win, x + 362 * s, y + 12 * s, 46 * s, 46 * s, 10 * s, glass, glassEdge, 1.5f);
    drawRoundRect(win, x + 368 * s, y + 18 * s, 16 * s, 12 * s, 4 * s, sf::Color(255, 255, 255, 34), CLEAR, 0);
    drawCircle(win, x + 411 * s, y + 68 * s, 13 * s, withAlpha(WARN, 50), CLEAR, 0);
    drawCircle(win, x + 410 * s, y + 68 * s, 6 * s, WARN, CLEAR, 0);
    drawRoundRect(win, x + 3 * s, y + 62 * s, 5 * s, 10 * s, 2 * s, DANGER, CLEAR, 0);
    drawRoundRect(win, x + 396 * s, y + 84 * s, 24 * s, 12 * s, 5 * s, sf::Color(60, 72, 96), CLEAR, 0);
    float angle = t * 220.0f;
    for (int w = 0; w < 2; w++) {
        float cx = x + (92 + w * 230) * s;
        float cy = y + 100 * s;
        drawCircle(win, cx, cy, 25 * s, sf::Color(14, 20, 34), CLEAR, 0);
        drawCircle(win, cx, cy, 21 * s, sf::Color(34, 38, 48), CLEAR, 0);
        drawCircle(win, cx, cy, 12 * s, sf::Color(170, 180, 200), CLEAR, 0);
        for (int k = 0; k < 3; k++) {
            float a = (angle + k * 60.0f) * PI / 180.0f;
            drawLine(win, cx - std::cos(a) * 10 * s, cy - std::sin(a) * 10 * s,
                     cx + std::cos(a) * 10 * s, cy + std::sin(a) * 10 * s, 2.0f, sf::Color(90, 100, 125));
        }
        drawCircle(win, cx, cy, 4 * s, sf::Color(70, 80, 100), CLEAR, 0);
    }
}

void drawMainMenu(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    float t = animTime(app);
    drawBackground(win);
    drawCircle(win, 90, 150, 150, withAlpha(TEAL, 9), CLEAR, 0);
    drawCircle(win, 470, 470, 170, withAlpha(SKY, 8), CLEAR, 0);
    drawHeaderBar(win, app);

    drawRoundRect(win, 50, 84, 232, 26, 13, withAlpha(TEAL, 35), CLEAR, 0);
    drawBoldText(win, f, "ISLAMABAD METRO BUS SERVICE", 64, 90, 12, TEAL);
    drawBoldText(win, f, "Your Journey", 50, 122, 44, WHITE_TEXT);
    drawBoldText(win, f, "Starts Here", 50, 172, 44, TEAL);
    drawText(win, f, "Smart, simple and secure", 52, 238, 18, MUTED);
    drawText(win, f, "metro bus reservations.", 52, 262, 18, MUTED);

    drawRouteMap(win, f, t, 70, 450, 322);

    drawGradientV(win, 0, 512, 520, 46, sf::Color(30, 42, 64), sf::Color(20, 30, 48));
    float offset = std::fmod(t * 70.0f, 60.0f);
    for (int k = -1; k < 9; k++) {
        float dx = k * 60.0f + offset;
        if (dx >= 0 && dx + 30 <= 520) drawRect(win, dx, 532, 30, 4, withAlpha(MUTED, 120), CLEAR, 0);
    }
    float bob = std::sin(t * 6.0f) * 1.2f;
    drawModernBus(win, f, 50, 396 + bob, 0.97f, t);

    drawCard(win, 570, 96, 290, 470, 20);
    drawBoldText(win, f, "Welcome", 590, 118, 28, WHITE_TEXT);
    drawText(win, f, "Choose how you want to continue", 590, 156, 14, MUTED);
    drawRect(win, 590, 188, 250, 1, BORDER, CLEAR, 0);
    drawText(win, f, "Secure booking  |  Live seat map", 590, 516, 13, MUTED);
    drawText(win, f, "Metro Transit, Islamabad", 590, 536, 13, MUTED);
}

void drawRegister(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Create Account", "Register once and book your metro bus seats in seconds.");
    drawCard(win, 250, 150, 400, 404, 20);
    drawCircle(win, 450, 150, 26, TEAL, BG2, 4);
    drawIcon(win, 0, 450, 150, 22, BG);
    drawBoldText(win, f, "Full Name", 280, 176, 14, MUTED);
    drawBoldText(win, f, "Username", 280, 256, 14, MUTED);
    drawBoldText(win, f, "Password (minimum 4 characters)", 280, 336, 14, MUTED);
}

void drawLogin(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    bool admin = (app->loginMode == 1);
    drawShell(win, app, admin ? "Administrator Login" : "Passenger Login",
              admin ? "Authorised staff only. Sign in to manage routes and reports."
                    : "Sign in to reserve seats and manage your bookings.");
    drawCard(win, 250, 160, 400, 324, 20);
    drawCircle(win, 450, 160, 26, admin ? SKY : TEAL, BG2, 4);
    drawIcon(win, admin ? 10 : 0, 450, 160, 22, BG);
    drawBoldText(win, f, "Username", 280, 190, 14, MUTED);
    drawBoldText(win, f, "Password", 280, 272, 14, MUTED);
}

void drawRoutes(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Passenger Dashboard", "Select a route, then view its seats to start a booking.");
    int myActive = 0;
    if (app->currentUser >= 0) {
        int pid = app->users[app->currentUser].passengerId;
        for (int i = 0; i < app->bookingCount; i++)
            if (app->bookings[i].passengerId == pid && app->bookings[i].status == "Active") myActive++;
    }
    int freeTotal = 0;
    for (int i = 0; i < app->routeCount; i++) freeTotal += countFree(app, i);
    drawStatCard(win, f, 40, 130, 260, 56, 4, SKY, std::to_string(app->routeCount), "Available routes");
    drawStatCard(win, f, 320, 130, 260, 56, 2, TEAL, std::to_string(myActive), "My active bookings");
    drawStatCard(win, f, 600, 130, 260, 56, 5, WARN, std::to_string(freeTotal), "Free seats today");

    float xs[6] = { 56, 330, 425, 520, 610, 690 };
    std::string h[6] = { "ROUTE", "DEPARTURE", "BUS NO", "FARE", "SEATS", "AVAILABLE" };
    drawTableHeader(win, f, 196, 26, h, xs, 6);
    for (int i = 0; i < app->routeCount; i++) {
        Route* r = &app->routes[i];
        float y = (float)(RT_ROW_Y + i * RT_PITCH);
        drawRow(win, y, 26, i, i == app->selectedRoute);
        int freeSeats = countFree(app, i);
        drawBoldText(win, f, "R" + std::to_string(r->routeId), 56, y + 4, 15, TEAL);
        drawText(win, f, shorten(r->name, 28), 90, y + 4, 15, WHITE_TEXT);
        drawText(win, f, r->departure, 330, y + 4, 15, WHITE_TEXT);
        drawText(win, f, r->busNo, 425, y + 4, 15, WHITE_TEXT);
        drawText(win, f, "Rs. " + std::to_string(r->fare), 520, y + 4, 15, WHITE_TEXT);
        drawText(win, f, std::to_string(r->capacity), 610, y + 4, 15, WHITE_TEXT);
        drawText(win, f, freeSeats == 0 ? std::string("FULL") : std::to_string(freeSeats), 690, y + 4, 15,
                 freeSeats == 0 ? DANGER : TEAL);
        float frac = (r->capacity > 0) ? (float)freeSeats / (float)r->capacity : 0.0f;
        drawRoundRect(win, 735, y + 10, 100, 6, 3, BG, CLEAR, 0);
        if (frac > 0) drawRoundRect(win, 735, y + 10, 100 * frac, 6, 3, freeSeats == 0 ? DANGER : TEAL, CLEAR, 0);
    }
    if (app->routeCount == 0)
        drawCenteredText(win, f, "No routes found (routes.txt is missing or empty).", 0, 300, 900, 30, 20, DANGER);
}

int seatX(int col) {
    int xs[4] = { 60, 118, 220, 278 };
    return xs[col];
}

int seatY(int row) {
    return SEAT_Y0 + row * SEAT_PITCH;
}

void drawSeat(sf::RenderWindow* win, sf::Font* f, float x, float y, sf::Color color,
              const std::string& label, bool reserved, sf::Color textColor) {
    if (reserved) drawRoundRect(win, x - 3, y - 3, SEAT_W + 6, SEAT_H + 6, 11, CLEAR, WARN, 2);
    drawRoundRect(win, x, y, SEAT_W, SEAT_H, 8, color, CLEAR, 0);
    drawRoundRect(win, x + 6, y + 3, SEAT_W - 12, 7, 3, sf::Color(0, 0, 0, 45), CLEAR, 0);
    drawCenteredText(win, f, label, x, y + 6, SEAT_W, SEAT_H - 6, 14, textColor, true);
}

void drawSeatMap(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    int r = app->selectedRoute;
    if (r < 0) return;
    Route* rt = &app->routes[r];
    drawShell(win, app, "Select Your Seats", "Tap a seat to select it. Tap again to deselect. Maximum 4 seats.");

    drawCard(win, 40, 130, 310, 440, 20);
    drawBoldText(win, f, "FRONT", 165, 136, 12, MUTED);
    drawCircle(win, 68, 144, 9, CLEAR, MUTED, 2);
    std::string letters[4] = { "A", "B", "C", "D" };
    for (int c = 0; c < 4; c++) drawBoldText(win, f, letters[c], (float)(seatX(c) + 22), 150, 13, MUTED);
    drawRoundRect(win, 172, 168, 46, 392, 10, sf::Color(22, 32, 50), CLEAR, 0);
    for (int k = 0; k < 18; k++) drawRect(win, 194, 178 + k * 21, 2, 10, withAlpha(MUTED, 60), CLEAR, 0);
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            char st = app->seats[r][row][col];
            sf::Color c = TEAL;
            sf::Color tc = BG;
            if (st == 'X') { c = DANGER; tc = WHITE_TEXT; }
            if (st == 'N') { c = sf::Color(60, 72, 96); tc = MUTED; }
            if (app->selected[row][col]) { c = SKY; tc = BG; }
            drawSeat(win, f, (float)seatX(col), (float)seatY(row), c, seatLabel(row, col), row < 2, tc);
        }
    }

    drawCard(win, 370, 130, 490, 76, 16);
    drawBoldText(win, f, "R" + std::to_string(rt->routeId) + "  " + shorten(rt->name, 30), 390, 140, 19, WHITE_TEXT);
    drawText(win, f, "Departure " + rt->departure + "   |   Bus " + rt->busNo + "   |   Rs. " +
                     std::to_string(rt->fare) + " per seat", 390, 172, 14, MUTED);
    drawTextRight(win, f, std::to_string(countFree(app, r)) + " free", 840, 142, 15, TEAL, true);

    drawLegendItem(win, f, 370, 216, TEAL, "Free");
    drawLegendItem(win, f, 440, 216, DANGER, "Booked");
    drawLegendItem(win, f, 530, 216, SKY, "Selected");
    drawRoundRect(win, 628, 218, 16, 16, 5, CLEAR, WARN, 2);
    drawText(win, f, "Rows 1-2: Women/Children", 652, 216, 14, MUTED);

    drawBoldText(win, f, "Passenger type", 370, 248, 14, MUTED);
    drawRoundRect(win, STUD_X, STUD_Y, 22, 22, 6, app->student ? TEAL : BG, app->student ? TEAL : BORDER, 2);
    if (app->student) {
        drawLine(win, STUD_X + 5, STUD_Y + 11, STUD_X + 9, STUD_Y + 16, 3, BG);
        drawLine(win, STUD_X + 9, STUD_Y + 16, STUD_X + 17, STUD_Y + 6, 3, BG);
    }
    drawText(win, f, "Student (20% discount)", STUD_X + 32, STUD_Y + 1, 17, WHITE_TEXT);

    int n = countSelected(app);
    double original, discount, total;
    calculateFare(rt, n, app->student, &original, &discount, &total);
    std::string list = "";
    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
            if (app->selected[row][col]) list += (list.empty() ? "" : ", ") + seatLabel(row, col);
    drawCard(win, 370, 360, 490, 156, 16);
    std::string labels[5] = { "Selected seats", "Number of seats", "Route fare", "Original fare", "Student discount" };
    std::string values[5];
    values[0] = list.empty() ? "none" : list;
    values[1] = std::to_string(n) + " / 4";
    values[2] = "Rs. " + std::to_string(rt->fare);
    values[3] = "Rs. " + money(original);
    values[4] = (discount > 0 ? "- Rs. " : "Rs. ") + money(discount);
    for (int i = 0; i < 5; i++) {
        drawText(win, f, labels[i], 392, 368.0f + i * 22.0f, 15, MUTED);
        drawTextRight(win, f, values[i], 838, 368.0f + i * 22.0f, 15, (i == 4 && discount > 0) ? TEAL : WHITE_TEXT, true);
    }
    drawRect(win, 392, 482, 446, 1, BORDER, CLEAR, 0);
    drawBoldText(win, f, "Final payable fare", 392, 488, 18, WHITE_TEXT);
    drawTextRight(win, f, "Rs. " + money(total), 838, 485, 22, TEAL, true);
}

void drawDashedLine(sf::RenderWindow* win, float x1, float x2, float y, sf::Color c) {
    for (float x = x1; x + 8 <= x2; x += 14) drawRect(win, x, y, 8, 2, c, CLEAR, 0);
}

void drawTicket(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Your Ticket", "Booking confirmed. Save the ticket or return to the routes.");
    if (app->lastTicket < 0 || app->lastTicket >= app->bookingCount) return;
    Booking* b = &app->bookings[app->lastTicket];
    int r = findRouteIndex(app, b->routeId);
    drawShadow(win, 170, 130, 560, 372, 20);
    drawRoundRect(win, 170, 130, 560, 372, 20, CARD, BORDER, 1);
    drawGradientV(win, 171, 131, 558, 56, TEAL, sf::Color(14, 150, 128));
    drawIcon(win, 1, 204, 159, 17, BG);
    drawBoldText(win, f, "METRO BUS TICKET", 232, 144, 22, BG);
    drawTextRight(win, f, "No. " + std::to_string(b->ticketNo), 706, 148, 20, BG, true);

    std::string labels[9] = { "PASSENGER", "DEPARTURE", "BUS NUMBER", "ROUTE", "SEATS", "NUMBER OF SEATS",
                              "ORIGINAL FARE", "DISCOUNT", "FINAL FARE" };
    std::string values[9];
    values[0] = shorten(userNameById(app, b->passengerId), 18);
    values[1] = (r >= 0) ? app->routes[r].departure : "-";
    values[2] = (r >= 0) ? app->routes[r].busNo : "-";
    values[3] = (r >= 0) ? shorten(app->routes[r].name, 26) : "Unknown";
    values[4] = b->seats;
    values[5] = std::to_string(b->numSeats);
    values[6] = "Rs. " + money(b->originalFare);
    values[7] = "Rs. " + money(b->discount);
    values[8] = "Rs. " + money(b->totalFare);
    float xs[3] = { 200, 400, 580 };
    for (int i = 0; i < 9; i++) {
        float x = xs[i % 3];
        float y = 206.0f + (i / 3) * 58.0f;
        drawText(win, f, labels[i], x, y, 12, MUTED);
        drawBoldText(win, f, values[i], x, y + 18, i == 8 ? 20 : 17, i == 8 ? TEAL : WHITE_TEXT);
    }
    sf::Color notch = backgroundAt(380);
    drawDashedLine(win, 196, 704, 381, BORDER);
    drawCircle(win, 170, 382, 14, notch, BORDER, 1);
    drawCircle(win, 730, 382, 14, notch, BORDER, 1);
    drawRect(win, 150, 366, 20, 32, notch, CLEAR, 0);
    drawRect(win, 730, 366, 20, 32, notch, CLEAR, 0);
    drawPill(win, f, 200, 410, b->status, b->status == "Active" ? TEAL : DANGER);
    drawText(win, f, "Show this ticket at the bus gate", 200, 440, 13, MUTED);
    float bx = 470;
    for (int i = 0; i < 44; i++) {
        int w = 1 + ((b->ticketNo * (i + 7) + i * i) % 3);
        drawRect(win, bx, 408, (float)w, 46, withAlpha(WHITE_TEXT, 210), CLEAR, 0);
        bx += w + 2.5f;
    }
    drawText(win, f, std::to_string(b->ticketNo), 470, 458, 12, MUTED);
}

void drawBookingTable(sf::RenderWindow* win, AppData* app, bool allView) {
    sf::Font* f = &app->font;
    if (allView) {
        float xs[6] = { 56, 125, 300, 540, 660, 760 };
        std::string h[6] = { "TICKET", "PASSENGER", "ROUTE", "SEATS", "FARE", "STATUS" };
        drawTableHeader(win, f, 132, 28, h, xs, 6);
    } else {
        float xs[7] = { 56, 125, 330, 410, 490, 640, 740 };
        std::string h[7] = { "TICKET", "ROUTE", "DEPARTURE", "BUS", "SEATS", "FARE", "STATUS" };
        drawTableHeader(win, f, 132, 28, h, xs, 7);
    }
    int total = countListed(app, allView);
    int first = app->bookPage * PAGE_SIZE;
    for (int k = 0; k < PAGE_SIZE; k++) {
        int idx = bookingIndexAt(app, allView, first + k);
        if (idx < 0) break;
        Booking* b = &app->bookings[idx];
        int r = findRouteIndex(app, b->routeId);
        float y = (float)(BK_ROW_Y + k * BK_PITCH);
        drawRow(win, y, 32, k, !allView && idx == app->selectedBooking);
        std::string rn = (r >= 0) ? app->routes[r].name : "Unknown";
        sf::Color sc = (b->status == "Active") ? TEAL : DANGER;
        drawBoldText(win, f, std::to_string(b->ticketNo), 56, y + 7, 15, SKY);
        if (allView) {
            drawText(win, f, shorten(userNameById(app, b->passengerId), 14), 125, y + 7, 15, WHITE_TEXT);
            drawText(win, f, shorten(rn, 24), 300, y + 7, 15, WHITE_TEXT);
            drawText(win, f, b->seats, 540, y + 7, 15, WHITE_TEXT);
            drawText(win, f, "Rs. " + money(b->totalFare), 660, y + 7, 15, WHITE_TEXT);
            drawPill(win, f, 756, y + 6, b->status, sc);
        } else {
            drawText(win, f, shorten(rn, 22), 125, y + 7, 15, WHITE_TEXT);
            drawText(win, f, (r >= 0) ? app->routes[r].departure : "-", 330, y + 7, 15, WHITE_TEXT);
            drawText(win, f, (r >= 0) ? app->routes[r].busNo : "-", 410, y + 7, 15, WHITE_TEXT);
            drawText(win, f, b->seats, 490, y + 7, 15, WHITE_TEXT);
            drawText(win, f, "Rs. " + money(b->totalFare), 640, y + 7, 15, WHITE_TEXT);
            drawPill(win, f, 736, y + 6, b->status, sc);
        }
    }
    if (total == 0)
        drawCenteredText(win, f, "No bookings found.", 0, 300, 900, 30, 22, MUTED);
    int pages = (total + PAGE_SIZE - 1) / PAGE_SIZE;
    if (pages < 1) pages = 1;
    drawTextRight(win, f, "Page " + std::to_string(app->bookPage + 1) + " of " + std::to_string(pages), 860, 498, 15, MUTED);
}

void drawMyBookings(sf::RenderWindow* win, AppData* app) {
    drawShell(win, app, "My Bookings", "Select a booking to cancel it. 80% of the fare is refunded.");
    drawBookingTable(win, app, false);
    int s = app->selectedBooking;
    if (s >= 0 && s < app->bookingCount) {
        Booking* b = &app->bookings[s];
        drawText(win, &app->font, "Selected ticket " + std::to_string(b->ticketNo) + ":  refund if cancelled = Rs. " +
                 money(b->totalFare * 0.80) + " (80%)", 40, 498, 15, TEAL);
    } else {
        drawText(win, &app->font, "Click a booking to select it for cancellation.", 40, 498, 15, MUTED);
    }
}

double totalRevenue(AppData* app) {
    double sum = 0;
    for (int i = 0; i < app->routeCount; i++) {
        int a, c;
        double rev;
        calcRouteReport(app, app->routes[i].routeId, &a, &c, &rev);
        sum += rev;
    }
    return sum;
}

void drawAdminPanel(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Administrator Dashboard", "Manage routes, review bookings and track revenue.");
    drawStatCard(win, f, 40, 132, 193, 80, 4, SKY, std::to_string(app->routeCount), "Routes");
    drawStatCard(win, f, 249, 132, 193, 80, 0, TEAL, std::to_string(app->userCount), "Passengers");
    drawStatCard(win, f, 458, 132, 193, 80, 2, WARN, std::to_string(app->bookingCount), "Bookings");
    drawStatCard(win, f, 667, 132, 193, 80, 3, TEAL, "Rs. " + money(totalRevenue(app)), "Revenue");
}

void drawRouteEditor(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Route Management",
              "Click a route to edit departure, capacity or fare. Fill all boxes to add a new route.");
    float xs[7] = { 52, 100, 360, 450, 555, 650, 745 };
    std::string h[7] = { "ID", "ROUTE", "DEPARTURE", "BUS NO", "CAPACITY", "FARE", "FREE" };
    drawTableHeader(win, f, 132, 26, h, xs, 7);
    for (int i = 0; i < app->routeCount; i++) {
        Route* r = &app->routes[i];
        float y = (float)(ED_ROW_Y + i * ED_PITCH);
        drawRow(win, y, 24, i, i == app->editRoute);
        drawBoldText(win, f, "R" + std::to_string(r->routeId), 52, y + 3, 14, TEAL);
        drawText(win, f, shorten(r->name, 32), 100, y + 3, 14, WHITE_TEXT);
        drawText(win, f, r->departure, 360, y + 3, 14, WHITE_TEXT);
        drawText(win, f, r->busNo, 450, y + 3, 14, WHITE_TEXT);
        drawText(win, f, std::to_string(r->capacity), 555, y + 3, 14, WHITE_TEXT);
        drawText(win, f, "Rs. " + std::to_string(r->fare), 650, y + 3, 14, WHITE_TEXT);
        drawText(win, f, std::to_string(countFree(app, i)), 745, y + 3, 14, WHITE_TEXT);
    }
    drawBoldText(win, f, "Route name", 40, 450, 13, MUTED);
    drawBoldText(win, f, "Departure", 300, 450, 13, MUTED);
    drawBoldText(win, f, "Bus number", 410, 450, 13, MUTED);
    drawBoldText(win, f, "Capacity", 540, 450, 13, MUTED);
    drawBoldText(win, f, "Fare (Rs.)", 650, 450, 13, MUTED);
}

void drawReport(sf::RenderWindow* win, AppData* app) {
    sf::Font* f = &app->font;
    drawShell(win, app, "Revenue Report", "Revenue = active tickets + 20% service charge kept from cancelled tickets.");
    float xs[6] = { 56, 320, 410, 490, 580, 650 };
    std::string h[6] = { "ROUTE", "BUS NO", "ACTIVE", "CANCELLED", "TOTAL", "REVENUE (RS.)" };
    drawTableHeader(win, f, 132, 26, h, xs, 6);
    double maxRev = 1;
    for (int i = 0; i < app->routeCount; i++) {
        int a, c;
        double rev;
        calcRouteReport(app, app->routes[i].routeId, &a, &c, &rev);
        if (rev > maxRev) maxRev = rev;
    }
    int sumActive = 0, sumCancelled = 0;
    double sumRevenue = 0;
    for (int i = 0; i < app->routeCount; i++) {
        int a, c;
        double rev;
        calcRouteReport(app, app->routes[i].routeId, &a, &c, &rev);
        sumActive += a;
        sumCancelled += c;
        sumRevenue += rev;
        float y = 162.0f + i * 32.0f;
        drawRow(win, y, 28, i, false);
        drawBoldText(win, f, "R" + std::to_string(app->routes[i].routeId), 56, y + 5, 15, TEAL);
        drawText(win, f, shorten(app->routes[i].name, 24), 90, y + 5, 15, WHITE_TEXT);
        drawText(win, f, app->routes[i].busNo, 320, y + 5, 15, WHITE_TEXT);
        drawText(win, f, std::to_string(a), 410, y + 5, 15, WHITE_TEXT);
        drawText(win, f, std::to_string(c), 490, y + 5, 15, WHITE_TEXT);
        drawText(win, f, std::to_string(a + c), 580, y + 5, 15, WHITE_TEXT);
        drawRoundRect(win, 650, y + 11, 90, 6, 3, BG, CLEAR, 0);
        if (rev > 0) drawRoundRect(win, 650, y + 11, (float)(90.0 * rev / maxRev), 6, 3, SKY, CLEAR, 0);
        drawText(win, f, money(rev), 752, y + 5, 15, WHITE_TEXT);
    }
    drawRoundRect(win, 40, 486, 820, 34, 8, mixColor(CARD, TEAL, 0.25f), TEAL, 1.5f);
    drawBoldText(win, f, "TOTAL", 56, 493, 16, WHITE_TEXT);
    drawBoldText(win, f, std::to_string(sumActive), 410, 493, 16, WHITE_TEXT);
    drawBoldText(win, f, std::to_string(sumCancelled), 490, 493, 16, WHITE_TEXT);
    drawBoldText(win, f, std::to_string(sumActive + sumCancelled), 580, 493, 16, WHITE_TEXT);
    drawBoldText(win, f, money(sumRevenue), 752, 493, 16, TEAL);
}

void drawAllBookings(sf::RenderWindow* win, AppData* app) {
    drawShell(win, app, "Booking Management", "Every booking made by every passenger.");
    drawBookingTable(win, app, true);
}

void drawScreen(sf::RenderWindow* win, AppData* app) {
    win->clear(BG);
    if (app->fade < 1.0f) app->fade += 0.12f;
    if (app->fade > 1.0f) app->fade = 1.0f;
    switch (app->screen) {
        case SCREEN_MENU:        drawMainMenu(win, app); break;
        case SCREEN_REGISTER:    drawRegister(win, app); break;
        case SCREEN_LOGIN:       drawLogin(win, app); break;
        case SCREEN_ROUTES:      drawRoutes(win, app); break;
        case SCREEN_SEATS:       drawSeatMap(win, app); break;
        case SCREEN_TICKET:      drawTicket(win, app); break;
        case SCREEN_MYBOOKINGS:  drawMyBookings(win, app); break;
        case SCREEN_ADMIN:       drawAdminPanel(win, app); break;
        case SCREEN_EDITOR:      drawRouteEditor(win, app); break;
        case SCREEN_REPORT:      drawReport(win, app); break;
        case SCREEN_ALLBOOKINGS: drawAllBookings(win, app); break;
        default: break;
    }
    drawBoxesForScreen(win, app);
    drawButtonsForScreen(win, app);
    drawMessageBar(win, app);
    if (app->fade < 1.0f)
        drawRect(win, 0, 0, 900, 650, withAlpha(BG, (int)((1.0f - app->fade) * 255.0f)), CLEAR, 0);
    win->display();
}

int findClickedButton(AppData* app, int mx, int my) {
    int s = app->screen;
    for (int i = 0; i < app->btnCount[s]; i++)
        if (isClicked(&app->btns[s][i], mx, my)) return i;
    return -1;
}

void clickMenu(sf::RenderWindow* win, AppData* app, int b) {
    if (b == 0) changeScreen(app, SCREEN_REGISTER);
    if (b == 1) { changeScreen(app, SCREEN_LOGIN); app->loginMode = 0; }
    if (b == 2) { changeScreen(app, SCREEN_LOGIN); app->loginMode = 1; }
    if (b == 3) {
        saveAll(app);
        win->close();
    }
}

void clickRegister(AppData* app, int b) {
    if (b == 0) registerPassenger(app);
    if (b == 1) changeScreen(app, SCREEN_MENU);
}

void clickLogin(AppData* app, int b) {
    if (b == 0) doLogin(app);
    if (b == 1) changeScreen(app, SCREEN_MENU);
}

void clickRoutes(AppData* app, int b, int mx, int my) {
    if (mx >= 40 && mx <= 860 && my >= RT_ROW_Y && (my - RT_ROW_Y) % RT_PITCH < 26) {
        int i = (my - RT_ROW_Y) / RT_PITCH;
        if (i >= 0 && i < app->routeCount) app->selectedRoute = i;
    }
    if (b == 0) {
        if (app->selectedRoute < 0) {
            showMessage(app, "Error: Please select a route first.", true);
        } else if (countFree(app, app->selectedRoute) == 0) {
            showMessage(app, "Error: Bus is full. Booking is closed for this route.", true);
        } else {
            int keep = app->selectedRoute;
            changeScreen(app, SCREEN_SEATS);
            app->selectedRoute = keep;
            app->passengerType = 0;
            app->student = false;
            clearSelection(app);
        }
    }
    if (b == 1) changeScreen(app, SCREEN_MYBOOKINGS);
    if (b == 2) {
        app->currentUser = -1;
        app->selectedRoute = -1;
        changeScreen(app, SCREEN_MENU);
        showMessage(app, "You have been logged out.", false);
    }
}

void clickSeat(AppData* app, int mx, int my) {
    int r = app->selectedRoute;
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            int x = seatX(col);
            int y = seatY(row);
            if (mx < x || mx > x + SEAT_W || my < y || my > y + SEAT_H) continue;
            char st = app->seats[r][row][col];
            if (st == 'X') {
                showMessage(app, "Seat " + seatLabel(row, col) + " is already booked. Choose another seat.", true);
            } else if (st == 'N') {
                showMessage(app, "Seat " + seatLabel(row, col) + " is not in service.", true);
            } else if (app->selected[row][col]) {
                app->selected[row][col] = false;
                showMessage(app, "Seat " + seatLabel(row, col) + " deselected.", false);
            } else if (row < 2 && app->passengerType == 0) {
                showMessage(app, "Rows 1 and 2 are reserved for Women/Children.", true);
            } else if (countSelected(app) >= MAX_SEATS_PER_BOOKING) {
                showMessage(app, "Only 1 to 4 seats are allowed in one booking.", true);
            } else {
                app->selected[row][col] = true;
                showMessage(app, "Seat " + seatLabel(row, col) + " selected.", false);
            }
        }
    }
}

void clickSeatMap(AppData* app, int b, int mx, int my) {
    if (app->selectedRoute < 0) return;
    clickSeat(app, mx, my);
    if (mx >= STUD_X && mx <= STUD_X + 250 && my >= STUD_Y - 4 && my <= STUD_Y + 26) app->student = !app->student;
    if (b == 0 || b == 1) {
        app->passengerType = b;
        if (b == 0) {
            bool removed = false;
            for (int row = 0; row < 2; row++)
                for (int col = 0; col < COLS; col++)
                    if (app->selected[row][col]) { app->selected[row][col] = false; removed = true; }
            if (removed) showMessage(app, "Rows 1 and 2 are only for Women/Children. Those seats were deselected.", true);
        }
    }
    if (b == 2) reserveSeats(app);
    if (b == 3) {
        clearSelection(app);
        changeScreen(app, SCREEN_ROUTES);
    }
}

void clickTicket(AppData* app, int b) {
    if (b == 0) saveTicketToFile(app);
    if (b == 1) changeScreen(app, SCREEN_ROUTES);
}

void clickBookingTable(AppData* app, bool allView, int b, int mx, int my) {
    int total = countListed(app, allView);
    if (!allView && mx >= 40 && mx <= 860 && my >= BK_ROW_Y && my < BK_ROW_Y + PAGE_SIZE * BK_PITCH) {
        int idx = bookingIndexAt(app, false, app->bookPage * PAGE_SIZE + (my - BK_ROW_Y) / BK_PITCH);
        if (idx >= 0) app->selectedBooking = idx;
    }
    if (b == 0 && app->bookPage > 0) app->bookPage--;
    if (b == 1 && (app->bookPage + 1) * PAGE_SIZE < total) app->bookPage++;
}

void clickMyBookings(AppData* app, int b, int mx, int my) {
    clickBookingTable(app, false, b, mx, my);
    if (b == 2) cancelBooking(app, app->selectedBooking);
    if (b == 3) changeScreen(app, SCREEN_ROUTES);
}

void clickAdmin(AppData* app, int b) {
    if (b == 0) changeScreen(app, SCREEN_EDITOR);
    if (b == 1) changeScreen(app, SCREEN_ALLBOOKINGS);
    if (b == 2) changeScreen(app, SCREEN_REPORT);
    if (b == 3) {
        changeScreen(app, SCREEN_MENU);
        showMessage(app, "Administrator logged out.", false);
    }
}

void clickEditor(AppData* app, int b, int mx, int my) {
    if (mx >= 40 && mx <= 860 && my >= ED_ROW_Y && my < ED_ROW_Y + MAX_ROUTES * ED_PITCH) {
        int i = (my - ED_ROW_Y) / ED_PITCH;
        if (i >= 0 && i < app->routeCount) {
            Route* r = &app->routes[i];
            app->editRoute = i;
            app->edName.text = r->name;
            app->edDep.text = r->departure;
            app->edBus.text = r->busNo;
            app->edCap.text = std::to_string(r->capacity);
            app->edFare.text = std::to_string(r->fare);
        }
    }
    if (b == 0) addRoute(app);
    if (b == 1) saveRouteChanges(app);
    if (b == 2) {
        saveRoutes(app);
        changeScreen(app, SCREEN_ADMIN);
    }
}

void handleClick(sf::RenderWindow* win, AppData* app, int mx, int my) {
    TextBox* list[5];
    int n = getScreenBoxes(app, list);
    if (n > 0) clickTextBoxes(list, n, mx, my);
    int b = findClickedButton(app, mx, my);
    switch (app->screen) {
        case SCREEN_MENU:        clickMenu(win, app, b); break;
        case SCREEN_REGISTER:    clickRegister(app, b); break;
        case SCREEN_LOGIN:       clickLogin(app, b); break;
        case SCREEN_ROUTES:      clickRoutes(app, b, mx, my); break;
        case SCREEN_SEATS:       clickSeatMap(app, b, mx, my); break;
        case SCREEN_TICKET:      clickTicket(app, b); break;
        case SCREEN_MYBOOKINGS:  clickMyBookings(app, b, mx, my); break;
        case SCREEN_ADMIN:       clickAdmin(app, b); break;
        case SCREEN_EDITOR:      clickEditor(app, b, mx, my); break;
        case SCREEN_REPORT:      if (b == 0) changeScreen(app, SCREEN_ADMIN); break;
        case SCREEN_ALLBOOKINGS:
            clickBookingTable(app, true, b, mx, my);
            if (b == 2) changeScreen(app, SCREEN_ADMIN);
            break;
        default: break;
    }
}

void handleKeyboard(AppData* app, unsigned int code) {
    if (code == 13) {
        if (app->screen == SCREEN_REGISTER) registerPassenger(app);
        if (app->screen == SCREEN_LOGIN) doLogin(app);
        return;
    }
    TextBox* list[5];
    int n = getScreenBoxes(app, list);
    for (int i = 0; i < n; i++)
        if (list[i]->isActive) handleTyping(list[i], code);
}

void updateView(sf::RenderWindow* window, unsigned int w, unsigned int h) {
    if (w == 0 || h == 0) return;
    float windowRatio = (float)w / (float)h;
    float viewRatio = 900.0f / 650.0f;
    float sizeX = 1.0f, sizeY = 1.0f, posX = 0.0f, posY = 0.0f;
    if (windowRatio > viewRatio) {
        sizeX = viewRatio / windowRatio;
        posX = (1.0f - sizeX) / 2.0f;
    } else {
        sizeY = windowRatio / viewRatio;
        posY = (1.0f - sizeY) / 2.0f;
    }
    sf::View view(sf::FloatRect(sf::Vector2f(0.0f, 0.0f), sf::Vector2f(900.0f, 650.0f)));
    view.setViewport(sf::FloatRect(sf::Vector2f(posX, posY), sf::Vector2f(sizeX, sizeY)));
    window->setView(view);
}

void handleEvents(sf::RenderWindow* window, AppData* app) {
    while (const std::optional event = window->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            saveAll(app);
            window->close();
        } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            updateView(window, resized->size.x, resized->size.y);
        } else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (mouse->button == sf::Mouse::Button::Left) {
                sf::Vector2f p = window->mapPixelToCoords(mouse->position);
                handleClick(window, app, (int)p.x, (int)p.y);
            }
        } else if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
            handleKeyboard(app, (unsigned int)text->unicode);
        }
    }
}

void initButtons(AppData* app) {
    for (int sc = 0; sc < SCREEN_COUNT; sc++) app->btnCount[sc] = 0;
    addButton(app, SCREEN_MENU, 590, 210, 250, 56, "Register", 1, 7);
    addButton(app, SCREEN_MENU, 590, 282, 250, 56, "Passenger Login", 0, 0);
    addButton(app, SCREEN_MENU, 590, 354, 250, 56, "Administrator Login", 3, 10);
    addButton(app, SCREEN_MENU, 590, 426, 250, 56, "Exit", 2, 6);
    addButton(app, SCREEN_REGISTER, 280, 424, 340, 50, "Register", 0);
    addButton(app, SCREEN_REGISTER, 280, 486, 340, 44, "Back", 1);
    addButton(app, SCREEN_LOGIN, 280, 362, 340, 50, "Login", 0);
    addButton(app, SCREEN_LOGIN, 280, 422, 340, 44, "Back", 1);
    addButton(app, SCREEN_ROUTES, 40, 536, 250, 46, "View Seats", 0, 5);
    addButton(app, SCREEN_ROUTES, 325, 536, 250, 46, "My Bookings", 3, 2);
    addButton(app, SCREEN_ROUTES, 610, 536, 250, 46, "Logout", 2, 6);
    addButton(app, SCREEN_SEATS, 370, 272, 150, 40, "General", 1);
    addButton(app, SCREEN_SEATS, 530, 272, 190, 40, "Women/Children", 1);
    addButton(app, SCREEN_SEATS, 370, 526, 260, 48, "Confirm Booking", 0);
    addButton(app, SCREEN_SEATS, 650, 526, 210, 48, "Back", 1);
    addButton(app, SCREEN_TICKET, 250, 520, 200, 48, "Save to File", 0);
    addButton(app, SCREEN_TICKET, 470, 520, 200, 48, "Back to Routes", 1);
    addButton(app, SCREEN_MYBOOKINGS, 40, 530, 100, 44, "Prev", 1);
    addButton(app, SCREEN_MYBOOKINGS, 150, 530, 100, 44, "Next", 1);
    addButton(app, SCREEN_MYBOOKINGS, 370, 530, 250, 44, "Cancel Booking", 2);
    addButton(app, SCREEN_MYBOOKINGS, 640, 530, 220, 44, "Back", 1);
    addButton(app, SCREEN_ADMIN, 40, 232, 402, 140, "Edit Routes", 4, 4, "Add routes, change time, fare, capacity");
    addButton(app, SCREEN_ADMIN, 458, 232, 402, 140, "All Bookings", 4, 8, "View every passenger booking");
    addButton(app, SCREEN_ADMIN, 40, 388, 402, 140, "Revenue Report", 4, 3, "Bookings per route and revenue");
    addButton(app, SCREEN_ADMIN, 458, 388, 402, 140, "Logout", 5, 6, "Leave the administrator panel");
    addButton(app, SCREEN_EDITOR, 40, 522, 250, 44, "Add Route", 0, 7);
    addButton(app, SCREEN_EDITOR, 325, 522, 250, 44, "Save Changes", 3);
    addButton(app, SCREEN_EDITOR, 610, 522, 250, 44, "Back", 1);
    addButton(app, SCREEN_REPORT, 325, 540, 250, 44, "Back", 1);
    addButton(app, SCREEN_ALLBOOKINGS, 40, 530, 100, 44, "Prev", 1);
    addButton(app, SCREEN_ALLBOOKINGS, 150, 530, 100, 44, "Next", 1);
    addButton(app, SCREEN_ALLBOOKINGS, 640, 530, 220, 44, "Back", 1);
}

void initTextBoxes(AppData* app) {
    setTextBox(&app->regName, 280, 196, 340, 44, false, 25);
    setTextBox(&app->regUser, 280, 276, 340, 44, false, 15);
    setTextBox(&app->regPass, 280, 356, 340, 44, true, 20);
    setTextBox(&app->logUser, 280, 210, 340, 44, false, 15);
    setTextBox(&app->logPass, 280, 292, 340, 44, true, 20);
    setTextBox(&app->edName, 40, 472, 250, 36, false, 30);
    setTextBox(&app->edDep, 300, 472, 100, 36, false, 5);
    setTextBox(&app->edBus, 410, 472, 120, 36, false, 10);
    setTextBox(&app->edCap, 540, 472, 100, 36, false, 2);
    setTextBox(&app->edFare, 650, 472, 100, 36, false, 4);
}

bool initApp(AppData* app) {
    if (!app->font.openFromFile("arial.ttf")) {
        std::cout << "ERROR: arial.ttf not found. Put it in the same folder as the program." << std::endl;
        return false;
    }
    app->routeCount = 0;
    app->userCount = 0;
    app->userCap = 4;
    app->users = new Passenger[app->userCap];
    app->bookingCount = 0;
    app->bookingCap = 4;
    app->bookings = new Booking[app->bookingCap];
    if (app->users == nullptr || app->bookings == nullptr) return false;
    app->nextUserId = 101;
    app->nextTicketNo = 5001;
    app->screen = SCREEN_MENU;
    app->loginMode = 0;
    app->currentUser = -1;
    app->selectedRoute = -1;
    app->passengerType = 0;
    app->student = false;
    app->lastTicket = -1;
    app->selectedBooking = -1;
    app->bookPage = 0;
    app->editRoute = -1;
    app->fade = 1.0f;
    app->message = "";
    app->messageIsError = false;
    clearSelection(app);
    initButtons(app);
    initTextBoxes(app);
    loadAll(app);
    return true;
}

int main() {
    AppData app;
    if (!initApp(&app)) return 1;
    sf::RenderWindow window(sf::VideoMode({900u, 650u}), "Online Metro Bus Seat Reservation System");
    window.setFramerateLimit(60);
    while (window.isOpen()) {
        handleEvents(&window, &app);
        drawScreen(&window, &app);
    }
    saveAll(&app);
    freeMemory(&app);
    return 0;
}
