#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <time.h>

typedef struct {
    int *arr;
    int left;
    int right;
} ThreadData;

void merge(int *arr, int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    int *L = (int *)malloc(n1 * sizeof(int));
    int *R = (int *)malloc(n2 * sizeof(int));

    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (L[i] <= R[j]) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }

    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
}

void seq_merge_sort(int *arr, int left, int right) {
    if (left < right) {
        int mid = left + (right - left) / 2;
        seq_merge_sort(arr, left, mid);
        seq_merge_sort(arr, mid + 1, right);
        merge(arr, left, mid, right);
    }
}

DWORD WINAPI worker_thread(LPVOID lpParam) {
    ThreadData *data = (ThreadData *)lpParam;
    seq_merge_sort(data->arr, data->left, data->right);
    return 0;
}

int main(int argc, char *argv[]) {
    SetConsoleOutputCP(CP_UTF8);

    if (argc < 3) {
        printf("ввод: %s <размер массива> <макс. потоков>\n", argv[0]);
        return 1;
    }

    int n = atoi(argv[1]);
    int num_threads = atoi(argv[2]);

    if (n <= 0 || num_threads <= 0) {
        printf("некорректные параметры\n");
        return 1;
    }

    if (num_threads > n) num_threads = n;

    int *arr = (int *)malloc(n * sizeof(int));
    if (!arr) return 1;

    srand((unsigned int)time(NULL));
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100000;
    }

    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    HANDLE *threads = (HANDLE *)malloc(num_threads * sizeof(HANDLE));
    ThreadData *tdata = (ThreadData *)malloc(num_threads * sizeof(ThreadData));

    int chunk_size = n / num_threads;

    for (int i = 0; i < num_threads; i++) {
        tdata[i].arr = arr;
        tdata[i].left = i * chunk_size;
        tdata[i].right = (i == num_threads - 1) ? (n - 1) : ((i + 1) * chunk_size - 1);

        threads[i] = CreateThread(NULL, 0, worker_thread, &tdata[i], 0, NULL);
    }

    WaitForMultipleObjects(num_threads, threads, TRUE, INFINITE);

    for (int i = 0; i < num_threads; i++) {
        CloseHandle(threads[i]);
    }

    for (int step = chunk_size; step < n; step *= 2) {
        for (int left = 0; left < n - step; left += 2 * step) {
            int mid = left + step - 1;
            int right = left + 2 * step - 1;
            if (right >= n) right = n - 1;
            merge(arr, left, mid, right);
        }
    }

    QueryPerformanceCounter(&end);
    double elapsed = (double)(end.QuadPart - start.QuadPart) / freq.QuadPart;

    printf("время: %.5f сек\n", elapsed);

    free(threads);
    free(tdata);
    free(arr);
    return 0;
}