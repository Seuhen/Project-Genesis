// Manually implemented searching and sorting algorithms.
#pragma once
namespace ds {
template <class T, class Less> void insertionSort(T* a, int n, Less less) {
    for (int i = 1; i < n; ++i) {
        T key = a[i]; int j = i - 1;
        while (j >= 0 && less(key, a[j])) { a[j + 1] = a[j]; --j; }
        a[j + 1] = key;
    }
}
// Quicksort (Lomuto partition, median-of-three pivot, insertion sort for small ranges). Sorts a[lo..hi].
template <class T, class Less> void quickSort(T* a, int lo, int hi, Less less) {
    while (lo < hi) {
        if (hi - lo < 12) { insertionSort(a + lo, hi - lo + 1, less); return; }
        int mid = lo + (hi - lo) / 2;
        if (less(a[mid], a[lo])) { T t = a[mid]; a[mid] = a[lo]; a[lo] = t; }
        if (less(a[hi], a[lo])) { T t = a[hi]; a[hi] = a[lo]; a[lo] = t; }
        if (less(a[hi], a[mid])) { T t = a[hi]; a[hi] = a[mid]; a[mid] = t; }
        T pivot = a[mid]; { T t = a[mid]; a[mid] = a[hi]; a[hi] = t; }
        int i = lo;
        for (int j = lo; j < hi; ++j) if (less(a[j], pivot)) { T t = a[i]; a[i] = a[j]; a[j] = t; ++i; }
        { T t = a[i]; a[i] = a[hi]; a[hi] = t; }
        if (i - lo < hi - i) { quickSort(a, lo, i - 1, less); lo = i + 1; }
        else { quickSort(a, i + 1, hi, less); hi = i - 1; }
    }
}
// Binary search on a sorted array. cmp(element, key) returns <0, 0, >0. Returns index or -1.
template <class T, class K, class Cmp> int binarySearch(const T* a, int n, const K& key, Cmp cmp) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2; int c = cmp(a[mid], key);
        if (c == 0) return mid;
        if (c < 0) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}
template <class T, class P> int linearSearch(const T* a, int n, P pred) {
    for (int i = 0; i < n; ++i) if (pred(a[i])) return i;
    return -1;
}
}
