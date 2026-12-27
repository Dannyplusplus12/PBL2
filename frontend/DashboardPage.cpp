#include "DashboardPage.h"
#include "ui_DashboardPage.h"

DashboardPage::DashboardPage(QWidget* parent)
    : QWidget(parent), ui(new Ui::DashboardPage) {
    ui->setupUi(this);

    ui->pageTitle->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    ui->cardBooks->installEventFilter(this);
    ui->cardCustomers->installEventFilter(this);
    ui->cardOverdue->installEventFilter(this);
    ui->cardBorrowing->installEventFilter(this);
    ui->cardBooksTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardBooksValue->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardCustomersTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardCustomersValue->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardOverdueTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardOverdueValue->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardBorrowingTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardBorrowingValue->setAttribute(Qt::WA_TransparentForMouseEvents);
    ui->cardBooks->setCursor(Qt::PointingHandCursor);
    ui->cardCustomers->setCursor(Qt::PointingHandCursor);
    ui->cardBorrowing->setCursor(Qt::PointingHandCursor);
    ui->cardOverdue->setCursor(Qt::PointingHandCursor);

    ui->overdueSection->setVisible(false);
    ui->overdueTable->setColumnCount(3);
    ui->overdueTable->setHorizontalHeaderLabels(
        QStringList() << "Khách hàng" << "Số điện thoại" << "Sách quá hạn");
    ui->overdueTable->horizontalHeader()->setStretchLastSection(true);
    ui->overdueTable->horizontalHeader()->setSectionsClickable(true);
    ui->overdueTable->horizontalHeader()->setSortIndicatorShown(true);
    ui->overdueTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->overdueTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    connect(ui->overdueTable->horizontalHeader(), &QHeaderView::sectionClicked,
            this, &DashboardPage::onTableHeaderClicked);
}

DashboardPage::~DashboardPage() {
    delete ui;
}

void DashboardPage::refresh() {
    refreshCards();
    refreshBorrowTable();
}

void DashboardPage::onBorrowingClicked() {
    if (m_detailsVisible && !m_showingOverdue) {
        m_detailsVisible = false;
    } else {
        m_detailsVisible = true;
        m_showingOverdue = false;
        m_sortCol = 2;
        m_sortAsc = true;  // dang muon: con it ngay nhat len dau
    }
    ui->overdueSection->setVisible(m_detailsVisible);
    if (m_detailsVisible)
        refreshBorrowTable();
}

void DashboardPage::onOverdueClicked() {
    if (m_detailsVisible && m_showingOverdue) {
        m_detailsVisible = false;
    } else {
        m_detailsVisible = true;
        m_showingOverdue = true;
        m_sortCol = 2;
        m_sortAsc = false; // qua han: qua nhieu ngay nhat len dau
    }
    ui->overdueSection->setVisible(m_detailsVisible);
    if (m_detailsVisible)
        refreshBorrowTable();
}

void DashboardPage::onTableHeaderClicked(int col) {
    if (col < 0 || col > 2) return;
    if (m_sortCol == col) m_sortAsc = !m_sortAsc;
    else {
        m_sortCol = col;
        m_sortAsc = (col == 2 && m_showingOverdue) ? false : true;
    }
    refreshBorrowTable();
}

bool DashboardPage::eventFilter(QObject* watched, QEvent* event) {
    if (watched == ui->cardBooks && event->type() == QEvent::MouseButtonPress) {
        emit booksClicked();
        return true;
    }
    if (watched == ui->cardCustomers && event->type() == QEvent::MouseButtonPress) {
        emit customersClicked();
        return true;
    }
    if (watched == ui->cardBorrowing && event->type() == QEvent::MouseButtonPress) {
        onBorrowingClicked();
        return true;
    }
    if (watched == ui->cardOverdue && event->type() == QEvent::MouseButtonPress) {
        onOverdueClicked();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void DashboardPage::refreshCards() {
    const int totalBooks     = (int)g_lib.getBooks().size();
    const int totalCustomers = (int)g_lib.getCustomers().size();

    int active  = 0;
    int overdue = 0;
    const List<Borrow>& borrows = g_lib.getBorrows();
    for (int i = 0; i < (int)borrows.size(); ++i) {
        if (borrows[i].isReturned())
            continue;
        ++active;
        if (isOverdue(borrows[i].getDueDate()))
            ++overdue;
    }

    ui->cardBooksValue->setText(QString::number(totalBooks));
    ui->cardCustomersValue->setText(QString::number(totalCustomers));
    ui->cardBorrowingValue->setText(QString::number(active));
    ui->cardOverdueValue->setText(QString::number(overdue));
}

void DashboardPage::refreshBorrowTable() {
    ui->overdueTable->setRowCount(0);
    const bool overdueOnly = m_showingOverdue;
    ui->sectionTitle->setText(overdueOnly ? "Khách hàng quá hạn" : "Khách hàng đang mượn");
    ui->overdueTable->setHorizontalHeaderLabels(
        QStringList() << "Khách hàng" << "Số điện thoại"
                      << (overdueOnly ? "Sách quá hạn" : "Sách đang mượn"));
    ui->overdueTable->horizontalHeader()->setSortIndicator(
        m_sortCol, m_sortAsc ? Qt::AscendingOrder : Qt::DescendingOrder);

    DashboardSortBy sortBy = DashboardSortBy::Urgency;
    if (m_sortCol == 0)      sortBy = DashboardSortBy::CustomerName;
    else if (m_sortCol == 1) sortBy = DashboardSortBy::Phone;

    List<int> order = g_lib.getSortedDashboardCustomerIndexes(overdueOnly, sortBy, m_sortAsc);

    const List<Customer>& customers = g_lib.getCustomers();
    const List<Borrow>& borrows = g_lib.getBorrows();

    for (int k = 0; k < order.size(); ++k) {
        const int ci = order[k];
        const int cid = customers[ci].getId();
        QStringList books;

        for (int bi = 0; bi < (int)borrows.size(); ++bi) {
            const Borrow& bw = borrows[bi];
            if (bw.getCustomerId() != cid || bw.isReturned())
                continue;
            if (overdueOnly != isOverdue(bw.getDueDate()))
                continue;
            Book* b = g_lib.findBook(bw.getBookId());
            if (overdueOnly) {
                books << QString("%1 (quá %2 ngày)")
                            .arg(b ? qs(b->getName()) : QString("?"))
                            .arg(overdueDays(bw.getDueDate()));
            } else {
                books << QString("%1 (Còn %2 ngày)")
                            .arg(b ? qs(b->getName()) : QString("?"))
                            .arg(daysUntil(bw.getDueDate()));
            }
        }

        if (books.isEmpty())
            continue;

        const int row = ui->overdueTable->rowCount();
        ui->overdueTable->insertRow(row);
        ui->overdueTable->setItem(row, 0, new QTableWidgetItem(qs(customers[ci].getName())));
        ui->overdueTable->setItem(row, 1, new QTableWidgetItem(qs(customers[ci].getPhone())));
        ui->overdueTable->setItem(row, 2, new QTableWidgetItem(books.join(";  ")));
    }
}
