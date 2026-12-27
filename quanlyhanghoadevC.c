#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define M 101                    /* so bucket: so nguyen to */
#define MA_LEN   16              /* ma hang toi da 15 ky tu */
#define TEN_LEN  64              /* ten hang toi da 63 ky tu */
#define FILE_DL  "hanghoa.csv"   /* tep du lieu nam cung thu muc chay */

typedef struct hanghoa {
    char   ma[MA_LEN];           /* khoa: ma hang (SKU), duy nhat */
    char   ten[TEN_LEN];
    double dongia;               /* don gia >= 0 */
    int    soluong;              /* so luong ton >= 0 */
} hanghoa;

typedef struct node {
    hanghoa      data;
    struct node* link;           /* nut ke tiep trong cung bucket */
} node;

node* butket[M];                 /* mang bucket: moi o la dau mot danh sach */

/* ---------- Nhap lieu an toan (thay cho gets, scanf, fflush(stdin)) ---------- */
static void docdong(const char* loinhac, char* buf, size_t n) {
    printf("%s", loinhac);
    if (fgets(buf, (int)n, stdin) == NULL) { buf[0] = '\0'; return; }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    else { int c; while ((c = getchar()) != '\n' && c != EOF) {} }   /* bo phan thua */
}
static int docso(const char* loinhac, int* kq) {
    char buf[64], * end;
    docdong(loinhac, buf, sizeof buf);
    long v = strtol(buf, &end, 10);
    if (end == buf || *end != '\0') { printf("Gia tri khong hop le!\n"); return 0; }
    *kq = (int)v; return 1;
}
static int docthuc(const char* loinhac, double* kq) {
    char buf[64], * end;
    docdong(loinhac, buf, sizeof buf);
    double v = strtod(buf, &end);
    if (end == buf || *end != '\0') { printf("Gia tri khong hop le!\n"); return 0; }
    *kq = v; return 1;
}
static void tieptuc(void) {
    char b[8];
    docdong("\nNhan Enter de tiep tuc...", b, sizeof b);
}

/* ---------- Ham bam cho chuoi: djb2 (tot hon cach chi dung chu cai dau) ---------- */
static unsigned hambam(const char* ma) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*ma++)) h = ((h << 5) + h) + c;   /* h*33 + c */
    return (unsigned)((h & 0xFFFFFFFFUL) % M);
}

void khoitao(node* b[]) { for (int i = 0; i < M; i++) b[i] = NULL; }

node* tra(node* b[], const char* ma) {
    for (node* p = b[hambam(ma)]; p != NULL; p = p->link)
        if (strcmp(p->data.ma, ma) == 0) return p;
    return NULL;
}
int kiemtra(node* b[], const char* ma) { return tra(b, ma) != NULL; }

/* Tra ve: 0 = thanh cong, 1 = trung ma, -1 = het bo nho */
int them(node* b[], hanghoa x) {
    if (kiemtra(b, x.ma)) return 1;
    node* p = malloc(sizeof(node));
    if (p == NULL) return -1;
    p->data = x;
    unsigned i = hambam(x.ma);
    p->link = b[i];              /* chen dau danh sach */
    b[i] = p;
    return 0;
}

/* Tra ve 1 neu xoa duoc, 0 neu khong co ma nay */
int xoa(node* b[], const char* ma) {
    node** pp = &b[hambam(ma)];  /* con tro cap hai: xu ly nut dau va giua nhu nhau */
    while (*pp != NULL) {
        if (strcmp((*pp)->data.ma, ma) == 0) {
            node* del = *pp;
            *pp = del->link;
            free(del);
            return 1;
        }
        pp = &(*pp)->link;
    }
    return 0;
}

/* Nhap kho (delta > 0) hoac xuat kho (delta < 0).
   Tra ve: 0 = ok, 1 = khong co ma, 2 = khong du hang */
int capnhatsoluong(node* b[], const char* ma, int delta) {
    node* p = tra(b, ma);
    if (p == NULL) return 1;
    if (p->data.soluong + delta < 0) return 2;
    p->data.soluong += delta;
    return 0;
}

void inds(node* b[]) {
    int dem = 0;
    printf("\n%-16s %-30s %12s %8s\n", "MA HANG", "TEN HANG", "DON GIA", "TON KHO");
    for (int i = 0; i < M; i++)
        for (node* p = b[i]; p != NULL; p = p->link, dem++)
            printf("%-16s %-30s %12.2f %8d\n", p->data.ma, p->data.ten,
                   p->data.dongia, p->data.soluong);
    printf("Tong cong: %d mat hang\n", dem);
}

/* Thong ke: so phan tu n, so bucket m, he so tai, chuoi dai nhat, so bucket rong */
void thongke(node* b[]) {
    int n = 0, dainhat = 0, rong = 0;
    for (int i = 0; i < M; i++) {
        int len = 0;
        for (node* p = b[i]; p != NULL; p = p->link) len++;
        n += len;
        if (len == 0) rong++;
        if (len > dainhat) dainhat = len;
    }
    printf("\nSo mat hang n = %d | So bucket m = %d | He so tai = %.3f\n",
           n, M, (double)n / M);
    printf("Chuoi dai nhat = %d | So bucket rong = %d\n", dainhat, rong);
}

void giaiphong(node* b[]) {
    for (int i = 0; i < M; i++) {
        node* p = b[i];
        while (p != NULL) { node* next = p->link; free(p); p = next; }
        b[i] = NULL;
    }
}

/* ---------- Tep CSV: moi dong  ma,ten,dongia,soluong ---------- */
void ghifile(node* b[], const char* tenfile) {
    FILE* f = fopen(tenfile, "w");
    if (f == NULL) { printf("Khong mo duoc tep %s de ghi!\n", tenfile); return; }
    int n = 0;
    for (int i = 0; i < M; i++)
        for (node* p = b[i]; p != NULL; p = p->link, n++)
            fprintf(f, "%s,%s,%.2f,%d\n", p->data.ma, p->data.ten,
                    p->data.dongia, p->data.soluong);
    fclose(f);
    printf("Da ghi %d mat hang vao %s\n", n, tenfile);
}

void docfile(node* b[], const char* tenfile) {
    FILE* f = fopen(tenfile, "r");
    if (f == NULL) {
        printf("Khong mo duoc tep %s (chua ghi file?)\n", tenfile);
        return;
    }
    char dong[256];
    int ok = 0, loi = 0;
    while (fgets(dong, sizeof dong, f) != NULL) {
        hanghoa x;
        int truong = sscanf(dong, " %15[^,],%63[^,],%lf,%d",
                            x.ma, x.ten, &x.dongia, &x.soluong);
        if (truong == 4 && x.dongia >= 0 && x.soluong >= 0 && them(b, x) == 0) ok++;
        else loi++;              /* sai dinh dang, gia/so luong am hoac trung ma */
    }
    fclose(f);
    printf("Da doc %d mat hang, bo qua %d dong loi/trung ma\n", ok, loi);
}

/* ---------- Chuong trinh chinh ---------- */
static int hople_chuoi(const char* s) { return s[0] != '\0' && strchr(s, ',') == NULL; }

int main(void) {
    int chon, so;
    hanghoa x;
    char ma[MA_LEN];
    node* p;
    khoitao(butket);
    do {
        printf("\n===== QUAN LY HANG HOA (BANG BAM) =====\n");
        printf("\t1. Them hang hoa\n\t2. Tra cuu theo ma\n\t3. Nhap/xuat kho\n");
        printf("\t4. In danh sach\n\t5. Xoa hang hoa\n\t6. Thong ke bang bam\n");
        printf("\t7. Ghi file\n\t8. Doc file\n\t0. Thoat\n");
        if (!docso("Nhap lua chon cua ban: ", &chon)) { chon = -1; continue; }
        switch (chon) {
        case 1:
            docdong("Ma hang: ", x.ma, sizeof x.ma);
            if (!hople_chuoi(x.ma)) {
                printf("Ma hang khong hop le (rong hoac co dau phay)!\n");
            }
            else if (kiemtra(butket, x.ma)) { printf("Ma hang nay da co!\n"); }
            else {
                docdong("Ten hang: ", x.ten, sizeof x.ten);
                if (!hople_chuoi(x.ten)) { printf("Ten hang khong hop le!\n"); break; }
                if (!docthuc("Don gia: ", &x.dongia) || x.dongia < 0) {
                    printf("Don gia phai >= 0!\n"); break;
                }
                if (!docso("So luong: ", &x.soluong) || x.soluong < 0) {
                    printf("So luong phai >= 0!\n"); break;
                }
                if (them(butket, x) == 0) printf("Them thanh cong!\n");
                else printf("Loi: het bo nho!\n");
            }
            tieptuc(); break;
        case 2:
            docdong("Nhap ma hang can tra: ", ma, sizeof ma);
            p = tra(butket, ma);
            if (p == NULL) printf("Khong tim thay ma %s\n", ma);
            else printf("Ma: %s | Ten: %s | Don gia: %.2f | Ton kho: %d\n",
                p->data.ma, p->data.ten, p->data.dongia, p->data.soluong);
            tieptuc(); break;
        case 3:
            docdong("Nhap ma hang: ", ma, sizeof ma);
            if (docso("So luong thay doi (duong: nhap, am: xuat): ", &so)) {
                int kq = capnhatsoluong(butket, ma, so);
                if (kq == 0)
                    printf("Cap nhat thanh cong! Ton moi: %d\n",
                           tra(butket, ma)->data.soluong);
                else if (kq == 1) printf("Khong tim thay ma hang!\n");
                else printf("Khong du hang de xuat!\n");
            }
            tieptuc(); break;
        case 4: inds(butket); tieptuc(); break;
        case 5:
            docdong("Nhap ma hang can xoa: ", ma, sizeof ma);
            printf(xoa(butket, ma) ? "Xoa thanh cong!\n" : "Ma hang nay khong co!\n");
            tieptuc(); break;
        case 6: thongke(butket); tieptuc(); break;
        case 7: ghifile(butket, FILE_DL); tieptuc(); break;
        case 8: docfile(butket, FILE_DL); tieptuc(); break;
        case 0: printf("Tam biet!\n"); break;
        default: printf("Lua chon khong hop le!\n");
        }
    } while (chon != 0);
    giaiphong(butket);
    return 0;
}
