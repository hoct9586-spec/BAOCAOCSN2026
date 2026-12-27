/*
 * CHUONG 4 - CHUONG TRINH THU NGHIEM BANG BAM (noi ket truc tiep, ham bam djb2)
 * In ra: (1) bang thong ke theo he so tai
 *         (2) bang do thoi gian tra cuu: bang bam vs mang
 *
 * Bien dich:  gcc -std=c11 -O0 -Wall -Wextra chuong4_thunghiem.c -o thunghiem -lm
 * Doi M: sua dong #define M ben duoi (101, 1009, 10007...) roi bien dich lai.
 * Dev-C++: Tools > Compiler Options > Language standard = ISO C11,
 *           nhan F12 (Rebuild All).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifndef M
#define M 101              /* so bucket: so nguyen to */
#endif
#define MA_LEN   16
#define TEN_LEN  64
#define SOTRUYVAN 20000    /* so lan tra cuu moi lan do */
#define SOLANDO   5        /* moi phep do lap 5 lan, lay trung vi */

typedef struct hanghoa {
    char   ma[MA_LEN];
    char   ten[TEN_LEN];
    double dongia;
    int    soluong;
} hanghoa;
typedef struct node { hanghoa data; struct node* link; } node;
node* butket[M];

void khoitao(node* b[]) { for (int i = 0; i < M; i++) b[i] = NULL; }

static unsigned hambam(const char* ma) {
    unsigned long h = 5381; int c;
    while ((c = (unsigned char)*ma++)) h = ((h << 5) + h) + c;      /* h*33 + c */
    return (unsigned)((h & 0xFFFFFFFFUL) % M);
}
node* tra(node* b[], const char* ma) {
    for (node* p = b[hambam(ma)]; p != NULL; p = p->link)
        if (strcmp(p->data.ma, ma) == 0) return p;
    return NULL;
}
int them(node* b[], hanghoa x) {
    if (tra(b, x.ma) != NULL) return 1;
    node* p = malloc(sizeof(node)); if (p == NULL) return -1;
    p->data = x; unsigned i = hambam(x.ma); p->link = b[i]; b[i] = p; return 0;
}
void giaiphong(node* b[]) {
    for (int i = 0; i < M; i++) {
        node* p = b[i];
        while (p) { node* n = p->link; free(p); p = n; }
        b[i] = NULL;
    }
}

/* Sinh n mat hang SP00001..SPn (n toi da 99999) */
void sinhdulieu(node* b[], int n) {
    for (int i = 1; i <= n; i++) {
        hanghoa x;
        sprintf(x.ma, "SP%05d", i);
        sprintf(x.ten, "Hang %d", i);
        x.dongia = 1000.0 + i;
        x.soluong = 10;
        them(b, x);
    }
}

/* Thong ke: n, chuoi dai nhat, so bucket rong */
void thongke(node* b[], int* n, int* dainhat, int* rong) {
    *n = *dainhat = *rong = 0;
    for (int i = 0; i < M; i++) {
        int len = 0;
        for (node* p = b[i]; p != NULL; p = p->link) len++;
        *n += len;
        if (len == 0) (*rong)++;
        if (len > *dainhat) *dainhat = len;
    }
}

static int sosanh_double(const void* a, const void* b) {
    double x = *(const double*)a, y = *(const double*)b;
    return (x > y) - (x < y);
}
static double trungvi(double* v, int k) {
    qsort(v, k, sizeof(double), sosanh_double);
    return v[k / 2];
}

/* Do thoi gian: tra cuu SOTRUYVAN ma ngau nhien (hat giong co dinh) */
static double do_bangbam(node* b[], int n) {
    char ma[MA_LEN]; int tim = 0; srand(2026);
    clock_t t0 = clock();
    for (int q = 0; q < SOTRUYVAN; q++) {
        sprintf(ma, "SP%05d", rand() % n + 1);
        if (tra(b, ma)) tim++;
    }
    double ms = 1000.0 * (clock() - t0) / CLOCKS_PER_SEC;
    if (tim != SOTRUYVAN) printf("CANH BAO: chi tim thay %d/%d ma!\n", tim, SOTRUYVAN);
    return ms;
}
static double do_mang(hanghoa* mang, int n) {
    char ma[MA_LEN]; int tim = 0; srand(2026);
    clock_t t0 = clock();
    for (int q = 0; q < SOTRUYVAN; q++) {
        sprintf(ma, "SP%05d", rand() % n + 1);
        for (int i = 0; i < n; i++) if (strcmp(mang[i].ma, ma) == 0) { tim++; break; }
    }
    double ms = 1000.0 * (clock() - t0) / CLOCKS_PER_SEC;
    if (tim != SOTRUYVAN) printf("CANH BAO: chi tim thay %d/%d ma!\n", tim, SOTRUYVAN);
    return ms;
}

int main(void) {
    int ns[] = {50, 100, 200, 500, 1000, 5000};
    printf("=== BANG 1: THONG KE THEO HE SO TAI (M = %d) ===\n", M);
    printf("%7s %9s %10s %10s %12s %12s\n", "n", "alpha", "dai nhat",
           "bucket rong", "rong (%)", "ly thuyet(%)");
    for (int k = 0; k < 6; k++) {
        khoitao(butket); sinhdulieu(butket, ns[k]);
        int n, d, r; thongke(butket, &n, &d, &r);
        double a = (double)n / M;
        printf("%7d %9.3f %10d %10d %12.1f %12.1f\n",
               n, a, d, r, 100.0 * r / M, 100.0 * exp(-a));
        giaiphong(butket);
    }

    int nb[] = {1000, 5000, 20000};
    printf("\n=== BANG 2: THOI GIAN %d LAN TRA CUU (ms, trung vi cua %d lan do), "
           "M = %d ===\n", SOTRUYVAN, SOLANDO, M);
    printf("%7s %14s %14s %10s\n", "n", "bang bam (ms)", "mang (ms)", "mang/bam");
    for (int k = 0; k < 3; k++) {
        int n = nb[k];
        khoitao(butket); sinhdulieu(butket, n);
        hanghoa* mang = malloc(n * sizeof(hanghoa));
        for (int i = 0; i < n; i++) sprintf(mang[i].ma, "SP%05d", i + 1);
        double tb[SOLANDO], tm[SOLANDO];
        for (int r = 0; r < SOLANDO; r++) {
            tb[r] = do_bangbam(butket, n);
            tm[r] = do_mang(mang, n);
        }
        double mb = trungvi(tb, SOLANDO), mm = trungvi(tm, SOLANDO);
        printf("%7d %14.1f %14.1f %10.1f\n", n, mb, mm, mb > 0 ? mm / mb : 0.0);
        free(mang); giaiphong(butket);
    }
    printf("\nGhi chu: so ms phu thuoc may; em ghi cau hinh may "
           "(CPU, RAM, he dieu hanh) vao bao cao.\n");
    printf("Nhan Enter de thoat...");
    getchar();                 /* giu cua so console khong bi dong ngay */
    return 0;
}
