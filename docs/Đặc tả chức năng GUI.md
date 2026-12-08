# Đặc tả chức năng giao diện và luồng nghiệp vụ

Tài liệu này mô tả phiên bản Qt GUI hiện tại của dự án, dựa trên mã nguồn trong `frontend/`, `backend/` và `models/`. Mục tiêu là chỉ ra người dùng nhìn thấy gì, sự kiện nào được phát sinh, dữ liệu được đọc hoặc thay đổi ra sao, hàm backend/model nào được gọi và dữ liệu được lưu ở đâu.

## 1. Kiến trúc xử lý chung

### 1.1. Các lớp chính

| Thành phần | Vai trò |
| --- | --- |
| `MainWindow` | Cửa sổ chính, điều hướng giữa ba màn hình bằng `QListWidget` + `QStackedWidget`. |
| `DashboardPage` | Hiển thị số liệu tổng quan và danh sách khách đang mượn/quá hạn. |
| `BorrowReturnPage` | Quản lý khách hàng, lịch sử mượn, trả sách, gia hạn và mở hộp thoại mượn. |
| `ManagementPage` | Quản lý sách, tác giả và thể loại. |
| `BookEntryDialog` | Hộp thoại nhập sách mới hoặc sửa thông tin sách. |
| `BorrowCartDialog` | Hộp thoại chọn nhiều sách và tạo các phiếu mượn. |
| `NameDialog` | Hộp thoại dùng chung để nhập tên tác giả/thể loại. |
| `Library` | Tầng nghiệp vụ trung tâm, giữ năm collection dữ liệu và các quy tắc mượn/xóa/khóa. |
| Các lớp model | `Author`, `Genre`, `Customer`, `Book`, `Borrow` đọc/ghi dữ liệu `.dat`. |

### 1.2. Đối tượng dữ liệu dùng chung

`frontend/globals.h` khai báo `extern Library g_lib`; đối tượng thực tế được định nghĩa trong `frontend/main.cpp`. Sau khi chương trình tìm được thư mục chứa `Data/`, `g_lib.load()` nạp:

| Collection | File |
| --- | --- |
| `g_lib.authors` | `Data/Author.dat` |
| `g_lib.genres` | `Data/Genre.dat` |
| `g_lib.customers` | `Data/Customer.dat` |
| `g_lib.books` | `Data/Book.dat` |
| `g_lib.borrows` | `Data/Borrow.dat` |

Khi chuyển trang trong `MainWindow::onNavChanged(int row)`, trang tương ứng được gọi `refresh()` để dựng lại dữ liệu trên UI từ trạng thái hiện tại của `g_lib`.

### 1.3. Quy tắc ngày và giới hạn nghiệp vụ

Các hàm nằm trong `backend/DateUtils.h`:

- `today()` lấy ngày hiện tại theo UTC+7, định dạng `YYYY-MM-DD`.
- `daysUntil(dueDate)` trả số ngày còn lại; giá trị âm nghĩa là đã quá hạn.
- `isOverdue(dueDate)` tương đương `daysUntil(dueDate) < 0`.
- `overdueDays(dueDate)` trả số ngày quá hạn, hoặc `0` nếu chưa quá hạn.
- `addDays(date, n)` cộng `n` ngày vào ngày đầu vào.

Các hằng số trong `backend/Library.h`:

- `Library::maxBorrowCopies = 5`: một khách chỉ được có tối đa 5 bản đang mượn chưa trả.
- `Library::maxBorrowDays = 30`: số ngày mượn mỗi phiếu nằm trong khoảng 1 đến 30.
- Một phiếu chỉ được gia hạn tối đa một lần.
- Gia hạn bị từ chối nếu khách bị khóa hoặc phiếu đã quá hạn trên 5 ngày.

## 2. Điều hướng cửa sổ chính

**File xử lý:** `frontend/MainWindow.cpp`, `frontend/MainWindow.ui`

Ba mục ở thanh điều hướng là `Tổng quan`, `Mượn trả`, `Quản lý`, tương ứng với index `0`, `1`, `2` của `contentStack`.

Luồng xử lý:

1. Người dùng chọn một dòng trong `navList`.
2. Signal `currentRowChanged` gọi `MainWindow::onNavChanged(row)`.
3. `contentStack` chuyển sang index tương ứng.
4. Trang được gọi `refresh()`:
   - index `0`: `DashboardPage::refresh()`;
   - index `1`: `BorrowReturnPage::refresh()`;
   - index `2`: `ManagementPage::refresh()`.

Đây là cơ chế đồng bộ chính sau khi quay lại một trang. Các thao tác trong cùng một trang thường tự gọi `refresh()` sau khi ghi dữ liệu.

## 3. Màn hình Tổng quan

**Files:** `frontend/DashboardPage.cpp`, `frontend/DashboardPage.ui`

### 3.1. Bốn thẻ thống kê

`DashboardPage::refreshCards()` duyệt trực tiếp các collection trong `g_lib`:

| Thẻ | Cách tính |
| --- | --- |
| Tổng số sách | `g_lib.books.size()`, tức số đầu sách, không phải tổng số bản. |
| Khách hàng | `g_lib.customers.size()`. |
| Đang mượn | Số phần tử `g_lib.borrows` có `!isReturned()`. |
| Quá hạn | Trong các phiếu chưa trả, đếm phiếu có `isOverdue(getDueDate())`. |

Thẻ `Đang mượn` và `Quá hạn` được cài `eventFilter`. Các label con được đặt `WA_TransparentForMouseEvents` để click vào toàn bộ thẻ vẫn được nhận.

### 3.2. Click thẻ Đang mượn / Quá hạn

- `onBorrowingClicked()` bật/tắt phần chi tiết và đặt `m_showingOverdue = false`.
- `onOverdueClicked()` bật/tắt phần chi tiết và đặt `m_showingOverdue = true`.
- Click lại đúng thẻ đang mở sẽ ẩn bảng.
- Khi mở, cả hai handler gọi `refreshBorrowTable()`.

`refreshBorrowTable()` duyệt từng khách hàng, sau đó duyệt các phiếu mượn của khách:

1. Bỏ qua phiếu khác khách hoặc đã trả.
2. Nếu đang xem quá hạn, chỉ giữ phiếu thỏa `isOverdue(dueDate)`.
3. Dùng `g_lib.findBook(bookId)` để đổi mã sách thành tên sách.
4. Gom nhiều sách của cùng khách vào một ô, phân cách bằng `;`.
5. Ghi khách bằng `getName()`, `getPhone()` và danh sách sách.

Các hàm backend được dùng là `Library::findBook()` và các hàm ngày `isOverdue()`, `overdueDays()`, `daysUntil()`. Bảng này chỉ đọc dữ liệu, không làm thay đổi file.

## 4. Màn hình Mượn trả

**Files:** `frontend/BorrowReturnPage.cpp`, `frontend/BorrowReturnPage.ui`

Màn hình gồm danh sách khách ở bên trái và khu vực chi tiết/form ở bên phải. `rightStack` có ba trạng thái:

- `placeholderPage`: chưa chọn khách;
- `formPage`: thêm hoặc sửa khách;
- `detailPage`: thông tin khách và bảng lịch sử mượn.

### 4.1. Tìm khách hàng và danh sách khách

Signal `searchEdit.textChanged` gọi `onSearchTextChanged()` rồi `rebuildCustomerList()`.

`rebuildCustomerList()`:

- Xóa danh sách cũ bằng `customerList->clear()`.
- Lấy chuỗi tìm kiếm sau `trimmed()`.
- Duyệt `g_lib.customers`.
- Giữ khách nếu tên **bắt đầu bằng** chuỗi tìm kiếm, hoặc số điện thoại bắt đầu bằng chuỗi tìm kiếm.
- Hiển thị tên và số điện thoại trên hai dòng.
- Thêm hậu tố `(khóa)` nếu `Customer::isLocked()` là `true`.
- Gắn `Customer::getId()` vào `Qt::UserRole`.
- Tô nền đỏ nếu `customerHasOverdue(id)` trả `true`.
- Cố gắng khôi phục khách đang được chọn sau khi lọc.

`customerHasOverdue()` duyệt `g_lib.borrows`, tìm phiếu cùng `customerId`, chưa trả và có `isOverdue(dueDate)`.

### 4.2. Chọn khách và xem chi tiết

Signal `customerList.currentItemChanged` gọi `onCustomerSelected()`:

1. Đọc ID từ `Qt::UserRole`.
2. Gán vào `m_selectedCustomerId`.
3. Gọi `showDetail(id)`.

`showDetail()` gọi `g_lib.findCustomer(id)`, sau đó hiển thị tên, số điện thoại, địa chỉ và trạng thái khóa. Nút khóa đổi thành `Khóa` hoặc `Mở khóa` theo `isLocked()`.

`fillCustomerTable(id)` lấy tất cả phiếu của khách, sắp xếp giảm dần theo ngày mượn rồi ID. Với mỗi phiếu, bảng hiển thị:

- tên sách qua `g_lib.findBook()`;
- ngày mượn và hạn trả;
- ngày trả nếu đã trả;
- trạng thái `Đã trả`, `Đang mượn`, hoặc `QUÁ HẠN n ngày`;
- hậu tố `(GH n)` nếu đã gia hạn.

Phiếu chưa trả có thêm hai nút động trong cột `Thao tác`: `Trả` và `Gia hạn`.

### 4.3. Nút Trả

Nút được tạo trong `fillCustomerTable()` theo từng phiếu chưa trả. Khi click:

1. Gọi `g_lib.returnBook(borrowId, today())`.
2. Nếu thành công, gọi `BorrowReturnPage::refresh()`.
3. Nếu thất bại, hiển thị `Không thể trả sách`.

Trong `Library::returnBook()`:

- tìm phiếu bằng `findBorrow()`;
- từ chối nếu không tồn tại hoặc đã trả;
- đặt `returned = true`, `returnDate = today()`;
- ghi toàn bộ `borrows` bằng `Borrow::save(PATH_BORROW, borrows)`.

### 4.4. Nút Gia hạn

Nút được tạo cho phiếu chưa trả. Khi click gọi `g_lib.Renew(borrowId, 5)`, tức gia hạn cố định thêm 5 ngày.

`Library::Renew()` kiểm tra:

- phiếu tồn tại và chưa trả;
- `extraDay > 0`;
- `renewCount < 1`;
- khách tồn tại và không bị khóa;
- phiếu chưa quá hạn trên 5 ngày.

Nếu hợp lệ, hàm cộng 5 ngày vào hạn trả, tăng `renewCount`, rồi gọi `Borrow::save()`. UI sau đó `refresh()` toàn trang.

### 4.5. Thêm khách hàng

Nút `Thêm khách hàng` gọi `onAddCustomerClicked()`:

- đặt `m_editingCustomerId = -1`;
- xóa ba ô tên, số điện thoại, địa chỉ;
- chuyển sang `formPage`.

Nút `Lưu` gọi `onSaveCustomerClicked()`:

- trim cả ba trường;
- chỉ bắt buộc tên không rỗng;
- tạo `Customer` mới với ID `nextId(g_lib.customers)`;
- đặt trạng thái khóa ban đầu là `false`;
- thêm vào `g_lib.customers`;
- gọi `Customer::save(PATH_CUSTOMER, g_lib.customers)`;
- chọn khách mới và gọi `refresh()`.

Không có kiểm tra trùng tên, trùng số điện thoại hoặc định dạng số điện thoại trong GUI hiện tại.

### 4.6. Sửa khách hàng

`Sửa` gọi `g_lib.findCustomer(m_selectedCustomerId)`, nạp dữ liệu vào form và đặt `m_editingCustomerId` bằng ID hiện tại.

Khi lưu, chương trình sửa trực tiếp `name`, `phone`, `address` trên đối tượng `Customer`, gọi `Customer::save()`, rồi `refresh()`. Trạng thái khóa hiện tại không bị thay đổi trong thao tác sửa.

### 4.7. Hủy form

`Hủy` không ghi dữ liệu. Nếu chưa có khách được chọn thì quay về `placeholderPage`; nếu đã có thì quay lại chi tiết khách bằng `showDetail(m_selectedCustomerId)`.

### 4.8. Khóa / mở khóa khách

`onToggleLockClicked()` gọi:

- `g_lib.unlockCustomer(id)` nếu khách đang khóa;
- `g_lib.lockCustomer(id)` nếu khách đang hoạt động.

Hai hàm tìm khách, đổi cờ `lock`, rồi gọi `Customer::save(PATH_CUSTOMER, customers)`. Sau đó UI `refresh()`.

Ngoài thao tác thủ công, `main.cpp` gọi `g_lib.lockOverdue(id)` cho từng khách ngay sau `g_lib.load()`. Hàm này tự khóa khách nếu có phiếu chưa trả quá hạn **trên 5 ngày**. Việc tự khóa chỉ chạy lúc khởi động, không tự chạy lại sau mỗi lần thời gian trôi qua trong khi ứng dụng đang mở.

### 4.9. Xóa khách hàng

`Xóa` yêu cầu xác nhận rồi gọi `g_lib.removeCustomer(id)`. `Library::removeCustomer()` từ chối nếu khách còn bất kỳ phiếu chưa trả nào; nếu không, xóa khách khỏi collection và gọi `Customer::save()`.

## 5. Hộp thoại mượn sách và giỏ hàng

**Files:** `frontend/BorrowCartDialog.cpp`, `frontend/BorrowCartDialog.ui`

Nút `Mượn sách` trên `BorrowReturnPage` trước tiên kiểm tra khách tồn tại và không bị khóa, sau đó mở `BorrowCartDialog(customerId)`.

### 5.1. Danh sách sách có thể chọn

`rebuildBookList()`:

- duyệt `g_lib.books`;
- gọi `g_lib.available(bookId)`;
- chỉ hiển thị sách còn ít nhất một bản;
- lọc theo tên sách **bắt đầu bằng** chuỗi tìm kiếm, không phân biệt hoa thường;
- hiển thị tên và số bản còn lại;
- lưu ID sách ở `Qt::UserRole`.

Khi chọn sách, `onBookSelected()` tính số lượng tối đa là:

`min(g_lib.available(bookId), remainingForSelectedBook())`.

Sau đó bật `qtySpin` và `addBtn` nếu số lượng tối đa lớn hơn 0.

### 5.2. Giỏ hàng

Giỏ hàng là `QVector<CartLine>` trong dialog, mỗi dòng gồm `bookId` và `qty`. Đây là dữ liệu tạm thời, chưa ghi file cho đến khi nhấn `Mượn`.

`remainingBorrowCopies()` tính:

`max(0, Library::maxBorrowCopies - currentActiveCopies())`.

`currentActiveCopies()` đếm số phiếu chưa trả của khách hiện tại. Vì vậy giới hạn 5 áp dụng theo **số bản/phiếu đang mượn**, không phải số đầu sách khác nhau.

Nút `Thêm vào giỏ` gọi `addToCart(bookId, qty)`, kiểm tra đồng thời:

- số bản hiện còn qua `g_lib.available()`;
- số lượng sách cùng ID đã có trong giỏ;
- số chỗ còn lại trong hạn mức 5 cuốn.

Nếu cùng sách đã có trong giỏ, số lượng dòng được cộng thêm nhưng không vượt số bản có sẵn. Nếu nhập vượt giới hạn, UI cảnh báo và giảm về mức cho phép.

Trong bảng giỏ:

- `QSpinBox` cho phép đổi số lượng;
- đặt số lượng về `0` sẽ xóa dòng;
- nút `Xóa` xóa dòng khỏi `m_cart`;
- mỗi thay đổi đều gọi `refreshCart()` để dựng lại bảng.

### 5.3. Chọn số ngày mượn và xác nhận

`daysSpin` có miền `1..Library::maxBorrowDays`, giá trị mặc định `5`.

Khi nhấn nút `Mượn` của dialog, `accept()`:

1. Kiểm tra khách còn tồn tại và chưa bị khóa.
2. Từ chối nếu giỏ rỗng.
3. Kiểm tra tổng số bản trong giỏ không vượt số chỗ còn lại.
4. Với từng dòng và từng bản, gọi `g_lib.borrow(customerId, bookId, days)` một lần.
5. Hiển thị số phiếu tạo thành công.
6. Đóng dialog bằng `QDialog::accept()`.

`Library::borrow()` kiểm tra khách, sách, trạng thái khóa, số bản còn, số ngày hợp lệ và `canBorrow()`. Khi hợp lệ, nó tạo một `Borrow` mới với:

- ID `nextId(borrows)`;
- ngày mượn `today()`;
- hạn trả `addDays(today(), days)`;
- `returned = false`, `renewCount = 0`;
- lưu bằng `Borrow::save(PATH_BORROW, borrows)`.

Do mỗi bản gọi `borrow()` riêng, một lần xác nhận giỏ hàng tạo nhiều dòng trong `Borrow.dat`, kể cả khi cùng một đầu sách được mượn nhiều bản.

## 6. Màn hình Quản lý

**Files:** `frontend/ManagementPage.cpp`, `frontend/ManagementPage.ui`

Màn hình có ba tab: `Sách`, `Tác giả`, `Thể loại`. Các bảng đều không cho sửa trực tiếp; người dùng phải dùng nút `Thêm`, `Sửa`, `Xóa`.

### 6.1. Tab Sách

#### Danh sách và tìm kiếm

`refreshBooks()` xóa bảng rồi duyệt `g_lib.books`. Mỗi dòng gồm:

`ID | Tên sách | Tác giả | Số lượng | Còn lại | Thể loại`.

Tác giả được đổi từ ID bằng `g_lib.findAuthor()`, thể loại được đổi từ từng ID bằng `g_lib.findGenre()`, còn số bản được tính bằng `g_lib.available(bookId)`.

Ô tìm kiếm gọi `onBookSearchChanged()` theo signal `textChanged`. Bộ lọc không phân biệt hoa thường và dùng `contains()`, khớp một phần tên sách hoặc tên tác giả.

ID được lưu thêm trong `Qt::UserRole`, nên các nút thao tác vẫn lấy đúng ID sau khi bảng đã lọc.

#### Nút Nhập sách

Mở `BookEntryDialog(Mode::New)`. Khi dialog trả `Accepted`, gọi `refreshBooks()`.

Chi tiết luồng trong `BookEntryDialog`:

1. `populateAuthors()` nạp combo bằng `g_lib.authors`.
2. `populateGenres()` nạp toàn bộ thể loại và checkbox.
3. Nút `Kiểm tra` hoặc Enter gọi `checkName()`.
4. `findBookByName()` dùng `normalize()` để tìm sách trùng tên, không phân biệt hoa thường và bỏ khoảng trắng thừa.
5. Nếu tìm thấy, tác giả/thể loại được tự điền theo sách cũ và số lượng được hiểu là số bản thêm.
6. Nếu không tìm thấy, dialog chuẩn bị tạo sách mới.

Khi nhấn OK, dialog kiểm tra lại tên lần cuối:

- Tên rỗng, tác giả chưa chọn hoặc số lượng không dương thì dừng.
- Nếu không có sách cùng tên, tạo `Book` mới với `nextId(g_lib.books)`, thêm vào collection và gọi `Book::save(PATH_BOOK, g_lib.books)`.
- Nếu tìm thấy cùng tên và tác giả, cùng tập thể loại thì cộng số lượng vào sách cũ rồi gọi `Book::save()`.
- Nếu cùng tên nhưng tác giả/thể loại khác, hỏi người dùng `Tạo sách mới`, `Thêm vào sách cũ` hoặc `Hủy`.
- `Thêm vào sách cũ` chỉ cộng số lượng và giữ nguyên metadata sách cũ.

Lưu ý: kiểm tra tìm sách theo tên trước, nhưng điều kiện trùng sách chính thức của `Library::bookExists()` là cùng tên **và cùng tác giả**. Vì vậy cùng tên khác tác giả có thể đi vào nhánh hỏi lựa chọn.

#### Nút Sửa sách

Lấy ID bằng `selectedBookId()`, mở `BookEntryDialog(Mode::Edit, id)`. Dialog:

- ẩn nút `Kiểm tra`;
- nạp sách bằng `g_lib.findBook()`;
- hiển thị tác giả/thể loại hiện tại;
- đặt số lượng tối thiểu bằng số bản đang mượn: `amount - g_lib.available(id)`.

Khi OK, kiểm tra `g_lib.bookExists(name, authorId, m_editBookId)`. Nếu không trùng, sửa trực tiếp tên, tác giả, số lượng và danh sách thể loại trên `Book`, sau đó gọi `Book::save()`.

Giới hạn số lượng tối thiểu bảo đảm không thể sửa tổng số bản thấp hơn số bản đang được mượn.

#### Nút Xóa sách

Sau xác nhận, gọi `g_lib.removeBook(id)`. `Library::removeBook()` từ chối nếu còn bất kỳ phiếu chưa trả nào cho sách; nếu không thì xóa sách khỏi collection và gọi `Book::save()`.

### 6.2. Tab Tác giả

#### Danh sách và tìm kiếm

`refreshAuthors()` duyệt `g_lib.authors`, hiển thị `ID | Tên tác giả`. Ô tìm kiếm gọi `refreshAuthors()` và lọc tên bằng `contains(filter, Qt::CaseInsensitive)`.

#### Thêm tác giả

`onAddAuthorClicked()` mở `NameDialog`, trim tên và kiểm tra rỗng. Sau đó gọi `g_lib.authorExists(name)`; nếu không trùng:

1. tạo `Author` với `nextId(g_lib.authors)`;
2. thêm vào collection;
3. gọi `Author::save(PATH_AUTHOR, g_lib.authors)`;
4. refresh bảng.

#### Sửa tác giả

Lấy ID bằng `selectedAuthorId()`, tìm đối tượng bằng `g_lib.findAuthor()`, mở dialog với tên cũ. Khi lưu, dùng `g_lib.authorExists(name, id)` để loại trừ chính bản ghi đang sửa, rồi sửa tên và gọi `Author::save()`.

#### Xóa tác giả

Gọi `g_lib.removeAuthor(id)`. Hàm từ chối nếu bất kỳ sách nào có `authorId` trùng ID; nếu hợp lệ thì xóa và gọi `Author::save()`.

### 6.3. Tab Thể loại

Tab này có luồng tương tự tác giả:

- `refreshGenres()` hiển thị `ID | Tên thể loại` và lọc bằng `contains()`;
- thêm dùng `g_lib.genreExists()`, `nextId(g_lib.genres)`, `Genre::save()`;
- sửa dùng `g_lib.findGenre()` và `g_lib.genreExists(name, id)`, sau đó `Genre::save()`;
- xóa dùng `g_lib.removeGenre(id)`.

`Library::removeGenre()` quét tất cả `Book::getGenreIds()` và từ chối nếu còn sách đang tham chiếu thể loại đó.

## 7. Bảng ánh xạ nút/sự kiện tới hàm xử lý

| Thành phần UI | Handler GUI | Hàm backend/model chính |
| --- | --- | --- |
| Điều hướng | `MainWindow::onNavChanged` | `DashboardPage::refresh`, `BorrowReturnPage::refresh`, `ManagementPage::refresh` |
| Card Đang mượn | `DashboardPage::onBorrowingClicked` | `findBook`, `isOverdue`, `daysUntil` |
| Card Quá hạn | `DashboardPage::onOverdueClicked` | `findBook`, `isOverdue`, `overdueDays` |
| Tìm khách | `rebuildCustomerList` | đọc `g_lib.customers`, `isOverdue` |
| Chọn khách | `onCustomerSelected` | `findCustomer`, `findBook` |
| Trả | lambda trong `fillCustomerTable` | `returnBook`, `today`, `Borrow::save` |
| Gia hạn | lambda trong `fillCustomerTable` | `Renew`, `addDays`, `Borrow::save` |
| Lưu khách | `onSaveCustomerClicked` | `nextId`, `Customer::save` |
| Khóa/mở khóa | `onToggleLockClicked` | `lockCustomer`, `unlockCustomer`, `Customer::save` |
| Xóa khách | `onDeleteCustomerClicked` | `removeCustomer`, `Customer::save` |
| Mở mượn sách | `onBorrowClicked` | kiểm tra `findCustomer`, mở `BorrowCartDialog` |
| Thêm vào giỏ | `onAddToCart` | `available`, đọc các borrow chưa trả |
| Xác nhận mượn | `BorrowCartDialog::accept` | `borrow`, `canBorrow`, `Borrow::save`, `today`, `addDays` |
| Nhập sách | `BookEntryDialog::accept` | `bookExists`, `nextId`, `Book::save` |
| Sửa sách | `BookEntryDialog::accept` | `findBook`, `bookExists`, `available`, `Book::save` |
| Xóa sách | `onDeleteBookClicked` | `removeBook`, `Book::save` |
| Thêm/sửa tác giả | `onAddAuthorClicked`, `onEditAuthorClicked` | `authorExists`, `findAuthor`, `nextId`, `Author::save` |
| Xóa tác giả | `onDeleteAuthorClicked` | `removeAuthor`, `Author::save` |
| Thêm/sửa thể loại | `onAddGenreClicked`, `onEditGenreClicked` | `genreExists`, `findGenre`, `nextId`, `Genre::save` |
| Xóa thể loại | `onDeleteGenreClicked` | `removeGenre`, `Genre::save` |

## 8. Dữ liệu được lưu và liên kết giữa các bảng

Các model dùng format một dòng cho một record:

| File | Format |
| --- | --- |
| `Author.dat` | `id|name` |
| `Genre.dat` | `id|name` |
| `Customer.dat` | `id|name|phone|address|lock` |
| `Book.dat` | `id|name|authorId|amount|g1 g2 g3` |
| `Borrow.dat` | `id|customerId|bookId|borrowDate|dueDate|returnDate|returned|renewCount` |

Liên kết logic:

- `Book.authorId` trỏ tới `Author.id`.
- `Book.genreIds` chứa các `Genre.id`.
- `Borrow.customerId` trỏ tới `Customer.id`.
- `Borrow.bookId` trỏ tới `Book.id`.

Các hàm `find...()` trong `Library` thực hiện nối các ID này khi hiển thị UI. Không có database transaction; mỗi thao tác save ghi lại toàn bộ file của loại dữ liệu tương ứng.

## 9. Các điểm cần lưu ý khi trình bày hoặc kiểm thử

1. `Tổng số sách` là số đầu sách (`books.size()`), còn cột `Số lượng` mới là tổng số bản của từng đầu sách.
2. `Library::available()` tính số bản còn lại bằng tổng số lượng trừ số phiếu chưa trả.
3. Khách bị khóa không thể mượn mới và cũng không thể gia hạn; vẫn có thể trả sách.
4. Tự động khóa quá hạn trên 5 ngày chỉ chạy lúc khởi động trong `main.cpp`; nút khóa thủ công không gọi `lockOverdue()`.
5. Ô tìm kiếm khách và danh sách sách trong dialog mượn dùng khớp tiền tố (`startsWith`), trong khi tìm sách ở tab Quản lý và tìm tác giả/thể loại dùng khớp một phần (`contains`).
6. Nhập sách cùng tên có thể là thao tác tăng số bản của sách cũ; nếu metadata khác, người dùng được chọn tạo sách mới hoặc cộng vào sách cũ.
7. Xóa sách/tác giả/thể loại/khách hàng đều có ràng buộc tham chiếu hoặc phiếu chưa trả để tránh mất dữ liệu đang được sử dụng.
8. Nếu nhiều thao tác mượn trong cùng một giỏ có lỗi tại thời điểm ghi, dialog vẫn tiếp tục thử các dòng còn lại và chỉ báo tổng số thành công; hiện tại không có rollback transaction.
9. `Library.h` là tầng nghiệp vụ nhưng các thao tác thêm/sửa một số entity trong GUI vẫn sửa trực tiếp collection public rồi gọi `Model::save()`. Vì vậy khi mở rộng hệ thống cần giữ đồng bộ cả collection trong RAM và file `.dat`.

## 10. Các file nên trích dẫn trong báo cáo

- Điều hướng: `frontend/MainWindow.cpp`, `frontend/MainWindow.ui`.
- Tổng quan: `frontend/DashboardPage.cpp`, `frontend/DashboardPage.ui`.
- Mượn trả: `frontend/BorrowReturnPage.cpp`, `frontend/BorrowReturnPage.ui`.
- Giỏ mượn: `frontend/BorrowCartDialog.cpp`, `frontend/BorrowCartDialog.ui`.
- Quản lý sách: `frontend/ManagementPage.cpp`, `frontend/BookEntryDialog.cpp`.
- Quản lý tác giả/thể loại: `frontend/ManagementPage.cpp`, `frontend/NameDialog.cpp`.
- Quy tắc nghiệp vụ: `backend/Library.h`.
- Ngày tháng: `backend/DateUtils.h`.
- Chuẩn hóa tên và sinh ID: `backend/utils.h`.
- Cấu trúc và lưu model: `models/Author.h`, `models/Genre.h`, `models/Customer.h`, `models/Book.h`, `models/Borrow.h`.