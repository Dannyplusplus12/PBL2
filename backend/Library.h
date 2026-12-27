#pragma once
#include "Author.h"
#include "Genre.h"
#include "Customer.h"
#include "Book.h"
#include "Borrow.h"
#include "DateUtils.h"
#include "Sort.h"

using namespace DateUtils;

// Tieu chi sap xep dung chung giua backend va frontend
enum class SimpleSortBy    { Id, Name };
enum class BookSortBy      { Id, Name, Author, Amount, Available };
enum class CustomerSortBy  { Default, Name, Id, Locked };
enum class BorrowSortBy    { BookName, BorrowDate, DueDate, ReturnDate, Status };
enum class DashboardSortBy { CustomerName, Phone, Urgency };

// duong dan file du lieu
const string PATH_AUTHOR   = "Data/Author.dat";
const string PATH_GENRE    = "Data/Genre.dat";
const string PATH_CUSTOMER = "Data/Customer.dat";
const string PATH_BOOK     = "Data/Book.dat";
const string PATH_BORROW   = "Data/Borrow.dat";

class Library {
private:
    List<Author>   authors;
    List<Genre>    genres;
    List<Customer> customers;
    List<Book>     books;
    List<Borrow>   borrows;

public:
    static constexpr int maxBorrowCopies = 5;
    static constexpr int maxBorrowDays = 30;

    // --- getter chi doc (khong cho ben ngoai sua truc tiep danh sach) ---
    const List<Author>&   getAuthors()   const { return authors;   }
    const List<Genre>&    getGenres()    const { return genres;    }
    const List<Customer>& getCustomers() const { return customers; }
    const List<Book>&     getBooks()     const { return books;     }
    const List<Borrow>&   getBorrows()   const { return borrows;   }

    // --- load ---
    void load() {
        authors   = Author::load(PATH_AUTHOR);
        genres    = Genre::load(PATH_GENRE);
        customers = Customer::load(PATH_CUSTOMER);
        books     = Book::load(PATH_BOOK);
        borrows   = Borrow::load(PATH_BORROW);

        // Dam bao 5 danh sach luon tang dan theo ID de dung Binary Search O(log n)
        auto byId = [](const auto& a, const auto& b) { return a.getId() < b.getId(); };
        SortUtils::mergeSort(authors,   byId);
        SortUtils::mergeSort(genres,    byId);
        SortUtils::mergeSort(customers, byId);
        SortUtils::mergeSort(books,     byId);
        SortUtils::mergeSort(borrows,   byId);
    }

    // --- tim theo id bang Binary Search O(log n) ---
    Author* findAuthor(int id) {
        int idx = SortUtils::binarySearchById(authors, id);
        return idx >= 0 ? &authors[idx] : NULL;
    }

    Genre* findGenre(int id) {
        int idx = SortUtils::binarySearchById(genres, id);
        return idx >= 0 ? &genres[idx] : NULL;
    }

    Customer* findCustomer(int id) {
        int idx = SortUtils::binarySearchById(customers, id);
        return idx >= 0 ? &customers[idx] : NULL;
    }

    Book* findBook(int id) {
        int idx = SortUtils::binarySearchById(books, id);
        return idx >= 0 ? &books[idx] : NULL;
    }

    Borrow* findBorrow(int id) {
        int idx = SortUtils::binarySearchById(borrows, id);
        return idx >= 0 ? &borrows[idx] : NULL;
    }

    // so ban con lai
    int available(int bookId) {
        Book* b = findBook(bookId);
        if (!b) return 0;
        int n = 0;
        for (int i = 0; i < (int)borrows.size(); i++)
            if (borrows[i].getBookId() == bookId && !borrows[i].isReturned()) n++;
        return b->getAmount() - n;
    }

    // kiểm tra số lượng sách / 1 khách đã mượn
    bool canBorrow (int customerId) {
        int cnt = 0;
        for (int i = 0; i < (int)borrows.size(); i++) {
            if (borrows[i].getCustomerId() == customerId && !borrows[i].isReturned())
                cnt++;
        }
        return cnt < maxBorrowCopies;
    }

    // khóa customer 
    bool lockCustomer (int customerId) {
        Customer* c = findCustomer(customerId);
        if (!c) return false;
        c->setLock(true);
        Customer::save(PATH_CUSTOMER, customers);
        return true; 
    }

    // mở khóa customer
    bool unlockCustomer (int customerId) {
        Customer* c = findCustomer(customerId);
        if (!c) return false;
        c->setLock(false);
        Customer::save(PATH_CUSTOMER, customers);
        return true; 
    }

    bool lockOverdue(int customerId) {
        Customer* customer = findCustomer(customerId);
        if (!customer)
            return false;

        for (int i = 0; i < (int)borrows.size(); i++)
        {
            if (borrows[i].getCustomerId() == customerId && !borrows[i].isReturned()
                && overdueDays(borrows[i].getDueDate()) > 5)
            {
                customer->setLock(true);
                Customer::save(PATH_CUSTOMER, customers);
                return true;
            }
        }
        return false;
    }

    // muon sach
    bool borrow(int customerId, int bookId, int daysBorrowed) {
        Customer* c = findCustomer(customerId);
        if (!c || c->isLocked()) return false;
        if (!findBook(bookId)) return false;
        if (available(bookId) <= 0) return false;
        if (daysBorrowed <= 0 || daysBorrowed > maxBorrowDays) return false;
        if (!canBorrow(customerId)) return false;

        Borrow bw;
        bw.setId(nextId(borrows));
        bw.setCustomerId(customerId);
        bw.setBookId(bookId);
        const string borrowDate = today();
        bw.setBorrowDate(borrowDate);
        bw.setDueDate(addDays(borrowDate, daysBorrowed));
        borrows.push_back(bw);
        Borrow::save(PATH_BORROW, borrows);
        return true;
    }

    // tra sach
    bool returnBook(int borrowId, const string& returnDate) {
        Borrow* bw = findBorrow(borrowId);
        if (!bw || bw->isReturned()) return false;
        bw->setReturned(true);
        bw->setReturnDate(returnDate);
        Borrow::save(PATH_BORROW, borrows);
        return true;
    }

    // gia hạn mượn
    bool Renew (int borrowId, int extraDay) {
        Borrow* b = findBorrow(borrowId);
        if (!b || b->isReturned()) return false;
        if (extraDay <= 0) return false;
        if (b->getRenewCount() >= 1) return false;

        Customer* c = findCustomer(b->getCustomerId());
        if (!c || c->isLocked()) return false;
        if (overdueDays(b->getDueDate()) > 5) return false;

        b->setDueDate(addDays(b->getDueDate(), extraDay));
        b->setRenewCount(b->getRenewCount() + 1);
        Borrow::save(PATH_BORROW, borrows);
        return true;
    }

    // --- them / cap nhat qua backend de giu tinh toan ven & luu file ---
    bool addAuthor(const string& name) {
        if (name.empty() || authorExists(name)) return false;
        Author a;
        a.setId(nextId(authors));
        a.setName(name);
        authors.push_back(a);
        Author::save(PATH_AUTHOR, authors);
        return true;
    }

    bool updateAuthor(int id, const string& name) {
        Author* a = findAuthor(id);
        if (!a || name.empty() || authorExists(name, id)) return false;
        a->setName(name);
        Author::save(PATH_AUTHOR, authors);
        return true;
    }

    bool addGenre(const string& name) {
        if (name.empty() || genreExists(name)) return false;
        Genre g;
        g.setId(nextId(genres));
        g.setName(name);
        genres.push_back(g);
        Genre::save(PATH_GENRE, genres);
        return true;
    }

    bool updateGenre(int id, const string& name) {
        Genre* g = findGenre(id);
        if (!g || name.empty() || genreExists(name, id)) return false;
        g->setName(name);
        Genre::save(PATH_GENRE, genres);
        return true;
    }

    int addCustomer(const string& name, const string& phone, const string& address) {
        if (name.empty()) return -1;
        Customer c;
        c.setId(nextId(customers));
        c.setName(name);
        c.setPhone(phone);
        c.setAddress(address);
        c.setLock(false);
        customers.push_back(c);
        Customer::save(PATH_CUSTOMER, customers);
        return c.getId();
    }

    bool updateCustomer(int id, const string& name, const string& phone, const string& address) {
        Customer* c = findCustomer(id);
        if (!c || name.empty()) return false;
        c->setName(name);
        c->setPhone(phone);
        c->setAddress(address);
        Customer::save(PATH_CUSTOMER, customers);
        return true;
    }

    bool addBook(const string& name, int authorId, int amount, const List<int>& genreIds) {
        if (name.empty() || authorId < 0 || amount <= 0 || bookExists(name, authorId)) return false;
        Book b;
        b.setId(nextId(books));
        b.setName(name);
        b.setAuthorId(authorId);
        b.setAmount(amount);
        b.setGenreIds(genreIds);
        books.push_back(b);
        Book::save(PATH_BOOK, books);
        return true;
    }

    bool updateBook(int id, const string& name, int authorId, int amount, const List<int>& genreIds) {
        Book* b = findBook(id);
        if (!b || name.empty() || authorId < 0 || amount <= 0 || bookExists(name, authorId, id)) return false;
        b->setName(name);
        b->setAuthorId(authorId);
        b->setAmount(amount);
        b->setGenreIds(genreIds);
        Book::save(PATH_BOOK, books);
        return true;
    }

    bool addBookAmount(int id, int extraAmount) {
        Book* b = findBook(id);
        if (!b || extraAmount <= 0) return false;
        b->setAmount(b->getAmount() + extraAmount);
        Book::save(PATH_BOOK, books);
        return true;
    }

    // xoa co kiem tra rang buoc
    bool removeAuthor(int id) {
        for (int i = 0; i < (int)books.size(); i++)
            if (books[i].getAuthorId() == id) return false;
        for (int i = 0; i < (int)authors.size(); i++) {
            if (authors[i].getId() == id) {
                authors.erase(i);
                Author::save(PATH_AUTHOR, authors);
                return true;
            }
        }
        return false;
    }

    bool removeGenre(int id) {
        for (int i = 0; i < (int)books.size(); i++) {
            const List<int>& gids = books[i].getGenreIds();
            for (int j = 0; j < (int)gids.size(); j++)
                if (gids[j] == id) return false;
        }
        for (int i = 0; i < (int)genres.size(); i++) {
            if (genres[i].getId() == id) {
                genres.erase(i);
                Genre::save(PATH_GENRE, genres);
                return true;
            }
        }
        return false;
    }

    bool removeBook(int id) {
        for (int i = 0; i < (int)borrows.size(); i++)
            if (borrows[i].getBookId() == id && !borrows[i].isReturned()) return false;
        for (int i = 0; i < (int)books.size(); i++) {
            if (books[i].getId() == id) {
                books.erase(i);
                Book::save(PATH_BOOK, books);
                return true;
            }
        }
        return false;
    }

    bool removeCustomer(int id) {
        for (int i = 0; i < (int)borrows.size(); i++)
            if (borrows[i].getCustomerId() == id && !borrows[i].isReturned()) return false;
        for (int i = 0; i < (int)customers.size(); i++) {
            if (customers[i].getId() == id) {
                customers.erase(i);
                Customer::save(PATH_CUSTOMER, customers);
                return true;
            }
        }
        return false;
    }

    //kiểm tra đã tồn tại chưa khi add mới
    bool authorExists(const string& name, int excludeId = 0) {
        string n = normalize(name);
        for (int i = 0; i < (int)authors.size(); i++)
            if (authors[i].getId() != excludeId && normalize(authors[i].getName()) == n)
                return true;
        return false;
    }

    bool genreExists(const string& name, int excludeId = 0) {
        string n = normalize(name);
        for (int i = 0; i < (int)genres.size(); i++)
            if (genres[i].getId() != excludeId && normalize(genres[i].getName()) == n)
                return true;
        return false;
    }

    bool bookExists(const string& name, int authorId, int excludeId = 0) {
        string n = normalize(name);
        for (int i = 0; i < (int)books.size(); i++)
            if (books[i].getId() != excludeId && books[i].getAuthorId() == authorId && normalize(books[i].getName()) == n)
                return true;
        return false;
    }

    // ============================================================
    // CAC HAM HO TRO & SAP XEP (tra ve List<int> chi so, khong lam xao tron mang goc)
    // ============================================================

    bool customerHasOverdue(int customerId) {
        for (int i = 0; i < borrows.size(); i++) {
            const Borrow& bw = borrows[i];
            if (bw.getCustomerId() == customerId && !bw.isReturned()
                && isOverdue(bw.getDueDate()))
                return true;
        }
        return false;
    }

    // So ngay qua han lon nhat cua khach (0 neu khong co sach qua han)
    int customerMaxOverdueDays(int customerId) {
        int maxDays = 0;
        for (int i = 0; i < borrows.size(); i++) {
            const Borrow& bw = borrows[i];
            if (bw.getCustomerId() == customerId && !bw.isReturned()) {
                int d = overdueDays(bw.getDueDate());
                if (d > maxDays) maxDays = d;
            }
        }
        return maxDays;
    }

    // So ngay con lai it nhat cua cac sach dang muon chua qua han
    int customerMinDaysUntilDue(int customerId) {
        int minDays = 1000000;
        for (int i = 0; i < borrows.size(); i++) {
            const Borrow& bw = borrows[i];
            if (bw.getCustomerId() == customerId && !bw.isReturned()
                && !isOverdue(bw.getDueDate())) {
                int d = daysUntil(bw.getDueDate());
                if (d < minDays) minDays = d;
            }
        }
        return minDays;
    }

    // Muc do uu tien trang thai phieu muon: 0 = Qua han, 1 = Dang muon, 2 = Da tra
    static int borrowStatusRank(const Borrow& bw) {
        if (bw.isReturned()) return 2;
        if (isOverdue(bw.getDueDate())) return 0;
        return 1;
    }

    // --- 1. Sap xep Sach ---
    List<int> getSortedBookIndexes(BookSortBy by, bool asc = true) {
        List<int> idx = SortUtils::makeIndexList(books.size());

        SortUtils::mergeSort(idx, [this, by, asc](int a, int b) {
            const Book& ba = books[a];
            const Book& bb = books[b];
            int diff = 0;

            if (by == BookSortBy::Id) {
                diff = ba.getId() - bb.getId();
            } else if (by == BookSortBy::Name) {
                diff = SortUtils::compareText(ba.getName(), bb.getName());
            } else if (by == BookSortBy::Author) {
                Author* aa = findAuthor(ba.getAuthorId());
                Author* ab = findAuthor(bb.getAuthorId());
                diff = SortUtils::compareText(aa ? aa->getName() : "", ab ? ab->getName() : "");
            } else if (by == BookSortBy::Amount) {
                diff = ba.getAmount() - bb.getAmount();
            } else if (by == BookSortBy::Available) {
                diff = available(ba.getId()) - available(bb.getId());
            }

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return ba.getId() < bb.getId(); // tie-break theo ID
        });
        return idx;
    }

    // --- 2. Sap xep Tac gia ---
    List<int> getSortedAuthorIndexes(SimpleSortBy by, bool asc = true) {
        List<int> idx = SortUtils::makeIndexList(authors.size());

        SortUtils::mergeSort(idx, [this, by, asc](int a, int b) {
            const Author& aa = authors[a];
            const Author& ab = authors[b];
            int diff = (by == SimpleSortBy::Id)
                     ? (aa.getId() - ab.getId())
                     : SortUtils::compareText(aa.getName(), ab.getName());

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return aa.getId() < ab.getId();
        });
        return idx;
    }

    // --- 3. Sap xep The loai ---
    List<int> getSortedGenreIndexes(SimpleSortBy by, bool asc = true) {
        List<int> idx = SortUtils::makeIndexList(genres.size());

        SortUtils::mergeSort(idx, [this, by, asc](int a, int b) {
            const Genre& ga = genres[a];
            const Genre& gb = genres[b];
            int diff = (by == SimpleSortBy::Id)
                     ? (ga.getId() - gb.getId())
                     : SortUtils::compareText(ga.getName(), gb.getName());

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return ga.getId() < gb.getId();
        });
        return idx;
    }

    // --- 4. Sap xep Khach hang ---
    List<int> getSortedCustomerIndexes(CustomerSortBy by, bool asc = true) {
        List<int> idx = SortUtils::makeIndexList(customers.size());

        SortUtils::mergeSort(idx, [this, by, asc](int a, int b) {
            const Customer& ca = customers[a];
            const Customer& cb = customers[b];
            int diff = 0;

            if (by == CustomerSortBy::Default) {
                // Uu tien khach qua han len dau, sau do sap theo ten A -> Z
                int oa = customerHasOverdue(ca.getId()) ? 0 : 1;
                int ob = customerHasOverdue(cb.getId()) ? 0 : 1;
                if (oa != ob) return oa < ob;
                diff = SortUtils::compareText(ca.getName(), cb.getName());
                if (diff != 0) return diff < 0;
                return ca.getId() < cb.getId();
            } else if (by == CustomerSortBy::Name) {
                diff = SortUtils::compareText(ca.getName(), cb.getName());
            } else if (by == CustomerSortBy::Id) {
                diff = ca.getId() - cb.getId();
            } else if (by == CustomerSortBy::Locked) {
                diff = (ca.isLocked() ? 1 : 0) - (cb.isLocked() ? 1 : 0);
            }

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return ca.getId() < cb.getId();
        });
        return idx;
    }

    // --- 5. Sap xep lich su muon cua 1 khach hang ---
    List<int> getSortedCustomerBorrowIndexes(int customerId, BorrowSortBy by, bool asc = false) {
        List<int> idx;
        for (int i = 0; i < borrows.size(); i++) {
            if (borrows[i].getCustomerId() == customerId)
                idx.push_back(i);
        }

        SortUtils::mergeSort(idx, [this, by, asc](int a, int b) {
            const Borrow& ba = borrows[a];
            const Borrow& bb = borrows[b];
            int diff = 0;

            if (by == BorrowSortBy::BookName) {
                Book* bookA = findBook(ba.getBookId());
                Book* bookB = findBook(bb.getBookId());
                diff = SortUtils::compareText(bookA ? bookA->getName() : "",
                                              bookB ? bookB->getName() : "");
            } else if (by == BorrowSortBy::BorrowDate) {
                diff = ba.getBorrowDate().compare(bb.getBorrowDate());
            } else if (by == BorrowSortBy::DueDate) {
                diff = ba.getDueDate().compare(bb.getDueDate());
            } else if (by == BorrowSortBy::ReturnDate) {
                diff = ba.getReturnDate().compare(bb.getReturnDate());
            } else if (by == BorrowSortBy::Status) {
                diff = borrowStatusRank(ba) - borrowStatusRank(bb);
            }

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return ba.getId() > bb.getId(); // phieu moi hon dung truoc
        });
        return idx;
    }

    // --- 6. Sap xep bang khach qua han / dang muon tren Dashboard ---
    List<int> getSortedDashboardCustomerIndexes(bool overdueOnly, DashboardSortBy by, bool asc = true) {
        List<int> idx = SortUtils::makeIndexList(customers.size());

        SortUtils::mergeSort(idx, [this, overdueOnly, by, asc](int a, int b) {
            const Customer& ca = customers[a];
            const Customer& cb = customers[b];
            int diff = 0;

            if (by == DashboardSortBy::CustomerName) {
                diff = SortUtils::compareText(ca.getName(), cb.getName());
            } else if (by == DashboardSortBy::Phone) {
                diff = ca.getPhone().compare(cb.getPhone());
            } else if (by == DashboardSortBy::Urgency) {
                if (overdueOnly) {
                    diff = customerMaxOverdueDays(ca.getId()) - customerMaxOverdueDays(cb.getId());
                } else {
                    diff = customerMinDaysUntilDue(ca.getId()) - customerMinDaysUntilDue(cb.getId());
                }
            }

            if (diff != 0) return SortUtils::applyOrder(diff, asc);
            return SortUtils::compareText(ca.getName(), cb.getName()) < 0;
        });
        return idx;
    }
};
