#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <random>
#include <ctime>
#include <algorithm>
#include <cstdio>

using namespace std;

// So luong ban ghi
const int AUTHOR_COUNT   = 20;
const int GENRE_COUNT    = 20;
const int BOOK_COUNT     = 20;
const int CUSTOMER_COUNT = 20;
const int BORROW_COUNT   = 60;

// Rang buoc theo backend/Library.h
const int MAX_BORROW_COPIES = 5;
const int MAX_BORROW_DAYS   = 30;
const int OVERDUE_LOCK_DAYS = 5;

mt19937 rng;

int randInt(int lo, int hi) {
    uniform_int_distribution<int> dist(lo, hi);
    return dist(rng);
}

string pick(const vector<string>& pool) {
    return pool[randInt(0, (int)pool.size() - 1)];
}

// ---------------- Data pools ----------------
const vector<string> AUTHOR_NAMES = {
    "Nguyen Nhat Anh", "To Hoai", "Nam Cao", "Vu Trong Phung", "Ngo Tat To",
    "Nguyen Du", "Xuan Dieu", "Han Mac Tu", "Nguyen Huy Thiep", "Bao Ninh",
    "Ho Anh Thai", "Nguyen Ngoc Tu", "Duong Thuy", "Nguyen Ngoc",
    "Le Luu", "Ma Van Khang", "Nguyen Khai", "To Huu", "Che Lan Vien", "Huy Can"
};

const vector<string> GENRE_NAMES = {
    "Kinh Di", "Tinh Cam", "Hai Huoc", "Trinh Tham", "Khoa Hoc Vien Tuong",
    "Lich Su", "Tam Ly", "Phieu Luu", "Kinh Dien", "Ngon Tinh",
    "Truyen Tranh", "Thieu Nhi", "Kinh Te", "Tam Linh", "Chinh Tri",
    "The Thao", "Du Lich", "Am Nhac", "Nghe Thuat", "Giao Duc"
};

const vector<string> BOOK_TITLES = {
    "Toi Thay Hoa Vang Tren Co Xanh", "Dat Rung Phuong Nam", "So Do",
    "Tat Den", "Truyen Kieu", "Vo Nhat", "Chi Pheo", "Nhat Ky Trong Tu",
    "Nhung Nguoi Khon Kho", "Doc Ta Ky Hiep", "Mat Biec", "Cho Toi Xin Mot Ve Di Tuoi Tho",
    "Song Xa Me", "Nhung Ngoi Sao Xa Xoi", "Vang Trang Va Nhung Vi Sao",
    "Ben Kia Song", "Mua Thu Vang", "Mien Dat Hua", "Con Duong Trai Nghiem", "Giac Mo My"
};

const vector<string> CUSTOMER_NAMES = {
    "Tran Van An", "Le Thi Binh", "Pham Van Cuong", "Hoang Thi Dung",
    "Vu Van Em", "Do Thi Phuong", "Bui Van Giang", "Dang Thi Hoa",
    "Ngo Van Inh", "Duong Thi Kim", "Ly Van Long", "Trinh Thi Mai",
    "Phan Van Nam", "Ta Thi Oanh", "Chu Van Phu", "Vuong Thi Quyen",
    "Luu Van Son", "Mai Thi Thu", "Dinh Van Uy", "Cao Thi Van"
};

const vector<string> ADDRESSES = {
    "22 Le Loi, Da Nang", "77 Bach Dang, Da Nang",
    "33 Nguyen Van Linh, Da Nang", "54 Nguyen Luong Bang, Da Nang",
    "115 Dien Bien Phu, Da Nang", "48 Tran Phu, Da Nang",
    "120 Hoang Dieu, Da Nang", "85 Nui Thanh, Da Nang",
    "19 Pham Van Dong, Da Nang", "62 Ong Ich Khiem, Da Nang"
};

const vector<string> PHONE_PREFIXES = { "03", "05", "07", "08", "09" };

// ---------------- Date helpers ----------------
struct Date {
    int y, m, d;
};

time_t toTimeT(const Date& date) {
    tm t{};
    t.tm_year = date.y - 1900;
    t.tm_mon  = date.m - 1;
    t.tm_mday = date.d;
    t.tm_hour = 12;
    return mktime(&t);
}

Date fromTimeT(time_t ts) {
    tm* result = localtime(&ts);
    return { result->tm_year + 1900, result->tm_mon + 1, result->tm_mday };
}

Date addDays(const Date& date, int days) {
    time_t ts = toTimeT(date) + (time_t)days * 24 * 60 * 60;
    return fromTimeT(ts);
}

int diffDays(const Date& a, const Date& b) {
    return (int)((toTimeT(b) - toTimeT(a)) / (24 * 60 * 60));
}

Date todayDate() {
    time_t now = time(nullptr);
    return fromTimeT(now);
}

// Lay ngay Chu nhat sap toi (neu hom nay la Chu nhat thi lay hom nay)
Date upcomingSunday(const Date& ref) {
    time_t ts = toTimeT(ref);
    tm* t = localtime(&ts);
    int daysUntilSunday = (7 - t->tm_wday) % 7; // tm_wday: 0=CN, 1=T2, ..., 6=T7
    return addDays(ref, daysUntilSunday);
}

string dateToStr(const Date& date) {
    char buf[16];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d", date.y, date.m, date.d);
    return string(buf);
}

string randomPhone() {
    string prefix = pick(PHONE_PREFIXES);
    string suffix;
    for (int i = 0; i < 8; ++i) {
        suffix += char('0' + randInt(0, 9));
    }
    return prefix + suffix;
}

// ---------------- Data structs ----------------
struct BookRec {
    int id;
    string name;
    int authorId;
    int amount;
    vector<int> genreIds;
};

struct CustomerRec {
    int id;
    string name;
    string phone;
    string address;
    bool locked;
};

struct BorrowRec {
    int id;
    int customerId;
    int bookId;
    Date borrowDate;
    Date dueDate;
    string returnDateStr;
    bool returned;
    int renewCount;
};

// ---------------- Generators ----------------
void genAuthor() {
    // format: id|name
    ofstream out("Author.dat");
    for (int i = 1; i <= AUTHOR_COUNT; ++i) {
        out << i << "|" << AUTHOR_NAMES[i - 1] << "\n";
    }
}

void genGenre() {
    // format: id|name
    ofstream out("Genre.dat");
    for (int i = 1; i <= GENRE_COUNT; ++i) {
        out << i << "|" << GENRE_NAMES[i - 1] << "\n";
    }
}

vector<BookRec> genBook() {
    // format: id|name|authorId|amount|g1 g2 g3
    vector<BookRec> books;
    ofstream out("Book.dat");

    for (int i = 1; i <= BOOK_COUNT; ++i) {
        BookRec b;
        b.id = i;
        b.name = BOOK_TITLES[i - 1];
        b.authorId = randInt(1, AUTHOR_COUNT);
        b.amount = randInt(8, 35); // du so luong de tranh het sach khi test muon

        int genreCount = randInt(1, 3);
        while ((int)b.genreIds.size() < genreCount) {
            int g = randInt(1, GENRE_COUNT);
            if (find(b.genreIds.begin(), b.genreIds.end(), g) == b.genreIds.end()) {
                b.genreIds.push_back(g);
            }
        }

        out << b.id << "|" << b.name << "|" << b.authorId << "|" << b.amount << "|";
        for (size_t j = 0; j < b.genreIds.size(); ++j) {
            if (j > 0) out << " ";
            out << b.genreIds[j];
        }
        out << "\n";
        books.push_back(b);
    }
    return books;
}

vector<CustomerRec> genCustomerData() {
    vector<CustomerRec> customers;
    for (int i = 1; i <= CUSTOMER_COUNT; ++i) {
        CustomerRec c;
        c.id = i;
        c.name = CUSTOMER_NAMES[i - 1];
        c.phone = randomPhone();
        c.address = pick(ADDRESSES);
        c.locked = false;
        customers.push_back(c);
    }
    return customers;
}

void saveCustomers(const vector<CustomerRec>& customers) {
    // format: id|name|phone|address|lock
    ofstream out("Customer.dat");
    for (const auto& c : customers) {
        out << c.id << "|" << c.name << "|" << c.phone << "|"
            << c.address << "|" << (c.locked ? "1" : "0") << "\n";
    }
}

void genBorrowAndUpdateCustomers(const vector<BookRec>& books,
                                  vector<CustomerRec>& customers,
                                  const Date& startDate,
                                  const Date& endDate,
                                  const Date& defenseDate) {
    // format: id|customerId|bookId|borrowDate|dueDate|returnDate|returned(0/1)|renewCount(0/1)
    vector<int> activeByCustomer(CUSTOMER_COUNT + 1, 0);
    vector<int> activeByBook(BOOK_COUNT + 1, 0);
    vector<bool> hasHeavyOverdue(CUSTOMER_COUNT + 1, false);
    vector<BorrowRec> borrows;

    const int totalDays = diffDays(startDate, endDate); // ~91 ngay (3 thang)
    const vector<int> loanDurations = { 7, 14, 21, 30 };

    auto pickCustomerForActive = [&]() -> int {
        for (int tries = 0; tries < 50; ++tries) {
            int cid = randInt(1, CUSTOMER_COUNT);
            if (activeByCustomer[cid] < MAX_BORROW_COPIES - 1) return cid;
        }
        return -1;
    };

    auto pickBookForActive = [&]() -> int {
        for (int tries = 0; tries < 50; ++tries) {
            int bid = randInt(1, BOOK_COUNT);
            if (activeByBook[bid] < books[bid - 1].amount - 1) return bid;
        }
        return -1;
    };

    // Phan bo du lieu de buoi bao ve thu 2 co du moi trang thai:
    // - 36 luot da tra (rai deu tu 3 thang truoc den Chu nhat sap toi)
    // - 10 luot dang muon & con han (hien o muc Khach hang dang muon)
    // - 6  luot qua han nhe 1-5 ngay (demo tinh nang Gia han)
    // - 8  luot qua han nang > 5 ngay (demo tinh nang Khoa tai khoan qua han)
    const int RETURNED_TARGET      = 36;
    const int ACTIVE_ON_TIME       = 10;
    const int ACTIVE_LIGHT_OVERDUE = 6;
    const int ACTIVE_HEAVY_OVERDUE = BORROW_COUNT - RETURNED_TARGET - ACTIVE_ON_TIME - ACTIVE_LIGHT_OVERDUE;

    // 1. Luot da tra (rai deu tu startDate den endDate)
    for (int i = 0; i < RETURNED_TARGET; ++i) {
        BorrowRec r;
        r.customerId = randInt(1, CUSTOMER_COUNT);
        r.bookId     = randInt(1, BOOK_COUNT);

        // Rai deu theo tung khoang ngay trong 3 thang
        int segStart = (i * totalDays) / RETURNED_TARGET;
        int segEnd   = ((i + 1) * totalDays) / RETURNED_TARGET;
        int offset   = randInt(segStart, max(segStart, min(segEnd, totalDays - 2)));
        r.borrowDate = addDays(startDate, offset);

        int days = loanDurations[randInt(0, (int)loanDurations.size() - 1)];
        r.dueDate = addDays(r.borrowDate, days);
        r.renewCount = (randInt(0, 4) == 0) ? 1 : 0;
        if (r.renewCount == 1) {
            r.dueDate = addDays(r.dueDate, 7);
        }

        // 75% tra dung han, 25% tra tre han nhung da tra xong
        int maxReturnOffset = max(1, diffDays(r.borrowDate, endDate));
        int targetReturnOffset;
        if (randInt(1, 100) <= 75) {
            targetReturnOffset = randInt(1, max(1, min(days, maxReturnOffset)));
        } else {
            targetReturnOffset = randInt(min(days + 1, maxReturnOffset), min(days + 10, maxReturnOffset));
        }
        Date retDate = addDays(r.borrowDate, targetReturnOffset);
        if (diffDays(retDate, endDate) < 0) retDate = endDate;

        r.returned = true;
        r.returnDateStr = dateToStr(retDate);
        borrows.push_back(r);
    }

    // 2. Luot dang muon va con han (dueDate >= defenseDate)
    for (int i = 0; i < ACTIVE_ON_TIME; ++i) {
        int cid = pickCustomerForActive();
        int bid = pickBookForActive();
        if (cid < 0 || bid < 0) break;

        BorrowRec r;
        r.customerId = cid;
        r.bookId     = bid;
        r.renewCount = (randInt(0, 3) == 0) ? 1 : 0;

        // Muon trong khoang 1-20 ngay truoc Chu nhat sap toi
        int borrowOffsetFromEnd = randInt(0, 18);
        r.borrowDate = addDays(endDate, -borrowOffsetFromEnd);
        if (diffDays(startDate, r.borrowDate) < 0) r.borrowDate = startDate;

        int days = (randInt(0, 1) == 0) ? 14 : 21;
        r.dueDate = addDays(r.borrowDate, days);
        // Dam bao con it nhat 1 ngay so voi thu 2 bao ve
        if (diffDays(defenseDate, r.dueDate) < 1) {
            int needed = diffDays(r.borrowDate, defenseDate) + randInt(2, 10);
            if (needed <= MAX_BORROW_DAYS) {
                r.dueDate = addDays(r.borrowDate, needed);
            } else {
                r.borrowDate = addDays(endDate, -randInt(0, 7));
                r.dueDate = addDays(r.borrowDate, 14);
            }
        }
        if (r.renewCount == 1) {
            r.dueDate = addDays(r.dueDate, 7);
        }

        r.returned = false;
        r.returnDateStr = "";
        activeByCustomer[cid]++;
        activeByBook[bid]++;
        borrows.push_back(r);
    }

    // 3. Luot dang muon va qua han nhe (1-5 ngay tinh den thu 2 bao ve)
    for (int i = 0; i < ACTIVE_LIGHT_OVERDUE; ++i) {
        int cid = pickCustomerForActive();
        int bid = pickBookForActive();
        if (cid < 0 || bid < 0) break;

        BorrowRec r;
        r.customerId = cid;
        r.bookId     = bid;
        r.renewCount = 0; // de co the demo nut Gia han

        int overdueBy = randInt(1, OVERDUE_LOCK_DAYS);
        r.dueDate    = addDays(defenseDate, -overdueBy);
        int days     = (randInt(0, 1) == 0) ? 14 : 21;
        r.borrowDate = addDays(r.dueDate, -days);
        if (diffDays(startDate, r.borrowDate) < 0) r.borrowDate = startDate;

        r.returned = false;
        r.returnDateStr = "";
        activeByCustomer[cid]++;
        activeByBook[bid]++;
        borrows.push_back(r);
    }

    // 4. Luot dang muon va qua han nang (> 5 ngay tinh den thu 2 bao ve)
    for (int i = 0; i < ACTIVE_HEAVY_OVERDUE; ++i) {
        int cid = pickCustomerForActive();
        int bid = pickBookForActive();
        if (cid < 0 || bid < 0) break;

        BorrowRec r;
        r.customerId = cid;
        r.bookId     = bid;
        r.renewCount = (randInt(0, 3) == 0) ? 1 : 0;

        int overdueBy = randInt(OVERDUE_LOCK_DAYS + 2, 45);
        r.dueDate    = addDays(defenseDate, -overdueBy);
        int days     = (randInt(0, 1) == 0) ? 14 : 21;
        r.borrowDate = addDays(r.dueDate, -days);
        if (diffDays(startDate, r.borrowDate) < 0) r.borrowDate = startDate;

        r.returned = false;
        r.returnDateStr = "";
        activeByCustomer[cid]++;
        activeByBook[bid]++;
        hasHeavyOverdue[cid] = true;
        borrows.push_back(r);
    }

    // Sap xep theo ngay muon tang dan cho dep va thuc te
    sort(borrows.begin(), borrows.end(), [](const BorrowRec& a, const BorrowRec& b) {
        return toTimeT(a.borrowDate) < toTimeT(b.borrowDate);
    });

    ofstream out("Borrow.dat");
    for (size_t i = 0; i < borrows.size(); ++i) {
        borrows[i].id = (int)i + 1;
        out << borrows[i].id << "|"
            << borrows[i].customerId << "|"
            << borrows[i].bookId << "|"
            << dateToStr(borrows[i].borrowDate) << "|"
            << dateToStr(borrows[i].dueDate) << "|"
            << borrows[i].returnDateStr << "|"
            << (borrows[i].returned ? "1" : "0") << "|"
            << borrows[i].renewCount << "\n";
    }

    // Khoa mot nua so khach qua han nang (>5 ngay), nua con lai de mo cho demo nut Khoa
    bool flip = true;
    for (int cid = 1; cid <= CUSTOMER_COUNT; ++cid) {
        if (hasHeavyOverdue[cid]) {
            customers[cid - 1].locked = flip;
            flip = !flip;
        }
    }

    cout << "Khoang thoi gian du lieu : " << dateToStr(startDate) << " -> " << dateToStr(endDate)
         << " (" << totalDays + 1 << " ngay)\n";
    cout << "Moc ngay bao ve (Thu 2) : " << dateToStr(defenseDate) << "\n";
    cout << "Tong luot muon sinh ra  : " << borrows.size() << "\n";
    cout << "  - Da tra              : " << RETURNED_TARGET << "\n";
    cout << "  - Dang muon con han   : " << ACTIVE_ON_TIME << "\n";
    cout << "  - Qua han nhe (1-5d)  : " << ACTIVE_LIGHT_OVERDUE << "\n";
    cout << "  - Qua han nang (>5d)  : " << ACTIVE_HEAVY_OVERDUE << "\n";
}

int main(int argc, char* argv[]) {
    unsigned int seed = 20261228;
    if (argc > 1) {
        seed = (unsigned int)strtoul(argv[1], nullptr, 10);
    }
    rng.seed(seed);

    Date today       = todayDate();
    Date endDate     = upcomingSunday(today); // Chu nhat sap toi
    Date startDate   = addDays(endDate, -91); // 3 thang truoc
    Date defenseDate = addDays(endDate, 1);   // Thu 2 bao ve

    genAuthor();
    genGenre();
    vector<BookRec> books = genBook();
    vector<CustomerRec> customers = genCustomerData();
    genBorrowAndUpdateCustomers(books, customers, startDate, endDate, defenseDate);
    saveCustomers(customers);

    cout << "Da sinh xong 5 file .dat (seed = " << seed << ").\n";
    return 0;
}
