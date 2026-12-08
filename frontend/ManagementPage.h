#pragma once
#include <QWidget>
#include "globals.h"

namespace Ui { class ManagementPage; }

class ManagementPage : public QWidget {
    Q_OBJECT
public:
    explicit ManagementPage(QWidget* parent = nullptr);
    ~ManagementPage() override;

    void refresh();
    void showBooksTab();

private slots:
    void onBookSearchChanged(const QString& text);
    void onAddBookClicked();
    void onEditBookClicked();
    void onDeleteBookClicked();

    void onAuthorSearchChanged(const QString& text);
    void onAddAuthorClicked();
    void onEditAuthorClicked();
    void onDeleteAuthorClicked();

    void onGenreSearchChanged(const QString& text);
    void onAddGenreClicked();
    void onEditGenreClicked();
    void onDeleteGenreClicked();

    void onBookHeaderClicked(int col);
    void onAuthorHeaderClicked(int col);
    void onGenreHeaderClicked(int col);

private:
    Ui::ManagementPage* ui;
    int  m_bookSortCol   = 0;
    bool m_bookSortAsc   = true;
    int  m_authorSortCol = 0;
    bool m_authorSortAsc = true;
    int  m_genreSortCol  = 0;
    bool m_genreSortAsc  = true;

    void refreshBooks();
    void refreshAuthors();
    void refreshGenres();

    int selectedBookId() const;
    int selectedAuthorId() const;
    int selectedGenreId() const;
};
