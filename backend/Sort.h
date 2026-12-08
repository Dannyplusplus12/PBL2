#pragma once
#include "List.h"
#include "utils.h"

namespace SortUtils {

// ============================================================
// 1. MERGE SORT (Sap xep tron) — O(n log n), on dinh (stable)
// ============================================================

// Tron 2 nua da sap xep: [left..mid] va [mid+1..right]
template<typename T, typename Compare>
void merge(List<T>& list, List<T>& temp, int left, int mid, int right, Compare cmp) {
    int i = left;       // con tro nua trai
    int j = mid + 1;    // con tro nua phai
    int k = left;       // vi tri ghi vao mang tam

    while (i <= mid && j <= right) {
        // Neu phan tu ben phai KHONG nho hon ben trai -> lay ben trai truoc (giu tinh on dinh)
        if (!cmp(list[j], list[i])) {
            temp[k++] = list[i++];
        } else {
            temp[k++] = list[j++];
        }
    }

    // Chep phan con lai cua nua trai (neu co)
    while (i <= mid) {
        temp[k++] = list[i++];
    }

    // Chep phan con lai cua nua phai (neu co)
    while (j <= right) {
        temp[k++] = list[j++];
    }

    // Chep ket qua tu mang tam nguoc lai mang chinh
    for (int p = left; p <= right; p++) {
        list[p] = temp[p];
    }
}

// De quy chia doi mang roi tron lai
template<typename T, typename Compare>
void mergeSortRec(List<T>& list, List<T>& temp, int left, int right, Compare cmp) {
    if (left >= right) return;              // mang 0 hoac 1 phan tu da sap xep

    int mid = left + (right - left) / 2;    // chia doi
    mergeSortRec(list, temp, left, mid, cmp);
    mergeSortRec(list, temp, mid + 1, right, cmp);
    merge(list, temp, left, mid, right, cmp);
}

// Ham goi chinh: sap xep List<T> theo ham so sanh cmp(a, b)
// cmp(a, b) == true nghia la a dung truoc b
template<typename T, typename Compare>
void mergeSort(List<T>& list, Compare cmp) {
    int n = list.size();
    if (n <= 1) return;

    // Tao mang tam dung chung cho toan bo qua trinh tron
    List<T> temp = list;
    mergeSortRec(list, temp, 0, n - 1, cmp);
}

// ============================================================
// 2. BINARY SEARCH (Tim kiem nhi phan theo ID) — O(log n)
//    Yeu cau: danh sach da duoc sap xep tang dan theo getId()
// ============================================================

template<typename T>
int binarySearchById(const List<T>& list, int id) {
    int left = 0;
    int right = list.size() - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        int midId = list[mid].getId();

        if (midId == id) return mid;
        if (midId < id)  left = mid + 1;
        else             right = mid - 1;
    }
    return -1; // khong tim thay
}

// ============================================================
// 3. HAM TIEN ICH HO TRO SO SANH
// ============================================================

// Tao danh sach chi so [0, 1, 2, ..., n - 1]
inline List<int> makeIndexList(int n) {
    List<int> idx;
    for (int i = 0; i < n; i++) {
        idx.push_back(i);
    }
    return idx;
}

// So sanh 2 chuoi khong phan biet hoa thuong, bo khoang trang thua
// Tra ve < 0 neu a < b, 0 neu bang nhau, > 0 neu a > b
inline int compareText(const string& a, const string& b) {
    string na = normalize(a);
    string nb = normalize(b);
    if (na < nb) return -1;
    if (na > nb) return 1;
    return 0;
}

// Ap dung chieu sap xep (asc = true: tang dan, asc = false: giam dan)
inline bool applyOrder(int diff, bool asc) {
    return asc ? (diff < 0) : (diff > 0);
}

} // namespace SortUtils
