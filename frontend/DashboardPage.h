#pragma once
#include <QWidget>
#include "globals.h"

namespace Ui { class DashboardPage; }

class DashboardPage : public QWidget {
    Q_OBJECT
public:
    explicit DashboardPage(QWidget* parent = nullptr);
    ~DashboardPage() override;

    void refresh();

signals:
    void booksClicked();
    void customersClicked();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onBorrowingClicked();
    void onOverdueClicked();
    void onTableHeaderClicked(int col);

private:
    Ui::DashboardPage* ui;
    bool m_detailsVisible = false;
    bool m_showingOverdue = false;
    int  m_sortCol        = 2;     // mac dinh: sap theo do khan cap (qua han nhieu / sap den han)
    bool m_sortAsc        = false;

    void refreshCards();
    void refreshBorrowTable();
};
