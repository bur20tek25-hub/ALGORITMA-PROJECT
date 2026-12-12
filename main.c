#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>   
#ifdef _WIN32
#include <windows.h>
#endif

#define N 8
#define C_SU 4186.0

/* ---------- Girdi fonksiyonlari ---------- */
void satirOku(char *s, int boyut)
{
    if (fgets(s, boyut, stdin) == NULL) {
        printf("\nGirdi sonlandi, program kapatiliyor.\n");
        exit(0);
    }
    if (strchr(s, '\n') == NULL) {          /* fazla uzun satiri temizle */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }
    *(s + strcspn(s, "\r\n")) = '\0';
}

void sayiOku(const char *mesaj, double *deger)
{
    char satir[100];
    char fazla;

    while (1) {
        printf("%s", mesaj);
        satirOku(satir, sizeof(satir));
        if (sscanf(satir, "%lf %c", deger, &fazla) == 1 && isfinite(*deger))
            return;
        printf("UYARI: Gecersiz giris. Sayi giriniz (ondalik icin nokta).\n");
    }
}

/* Negatif olamayan buyuklukler: ternary ile mutlak deger */
void pozitifOku(const char *mesaj, double *deger)
{
    sayiOku(mesaj, deger);
    *deger = (*deger < 0) ? -(*deger) : *deger;
}

/* Paydada yer alan ve sifir olamayan buyuklukler */
void sifirsizOku(const char *mesaj, double *deger)
{
    pozitifOku(mesaj, deger);
    while (*deger == 0) {
        printf("UYARI: Bu değer sıfır olamaz, tekrar giriniz.\n");
        pozitifOku(mesaj, deger);
    }
}

/* ---------- Ortak cikti fonksiyonlari ---------- */
double *sonucAyir(void)
{
    double *sonuc = (double *)calloc(N, sizeof(double));
    if (sonuc == NULL)
        printf("UYARI: Bellek ayrilamadi!\n");
    return sonuc;
}

/* UTF-8 harfleri (u, s, i...) hizayi bozmasin diye karakter sayarak doldurur */
void adYazdir(const char *ad)
{
    const char *p;
    int uzunluk = 0;

    for (p = ad; *p != '\0'; p++)
        if (((unsigned char)*p & 0xC0) != 0x80)
            uzunluk++;
    printf("%s%*s", ad, 12 - uzunluk, "");
}

void tutanakBasligi(const char *muhendis, const char *sicil,
                    int no, const char *deneyAdi)
{
    printf("\n========== DENEY TUTANAĞI ==========\n");
    printf("Mühendis : %s\n", muhendis);
    printf("Sicil No : %s\n", sicil);
    printf("Deney %d  : %s\n", no, deneyAdi);
}

void enBuyukEnKucuk(const double *sonuclar, int n, int *maxIndis, int *minIndis)
{
    int i;
    *maxIndis = 0;
    *minIndis = 0;
    for (i = 1; i < n; i++) {   /* > ve < : esitlikte kucuk indis kalir */
        if (*(sonuclar + i) > *(sonuclar + *maxIndis))
            *maxIndis = i;
        if (*(sonuclar + i) < *(sonuclar + *minIndis))
            *minIndis = i;
    }
}

void ozetYazdir(const char **adlar, const double *sonuc, const char *birim)
{
    int maxI, minI;
    enBuyukEnKucuk(sonuc, N, &maxI, &minI);
    printf("------------------------------------\n");
    printf("En yüksek : %s (%.2f %s)\n", *(adlar + maxI), *(sonuc + maxI), birim);
    printf("En düşük  : %s (%.2f %s)\n", *(adlar + minI), *(sonuc + minI), birim);
}

void sonuclariYazdir(const char **adlar, const double *sonuc,
                     const char *sembol, const char *birim)
{
    int i;
    printf("------------------------------------\n");
    for (i = 0; i < N; i++) {
        adYazdir(*(adlar + i));
        printf(": %s = %.2f %s\n", sembol, *(sonuc + i), birim);
    }
    ozetYazdir(adlar, sonuc, birim);
}

/* ---------- Deneyler ---------- */
void isiMiktari(const char **adlar, const double *c,
                const double *m, const double *dT)
{
    double *Q = sonucAyir();
    int i;
    if (Q == NULL) return;

    for (i = 0; i < N; i++)
        *(Q + i) = *m * *(c + i) * *dT;

    printf("Girdiler : m = %g kg, ΔT = %g °C\n", *m, *dT);
    sonuclariYazdir(adlar, Q, "Q", "J");
    if (*m == 0 || *dT == 0)
        printf("Yorum: Isı alışverişi yok.\n");
    else if (*dT < 0)
        printf("Yorum: ΔT < 0, cisim ısı verdi.\n");
    else
        printf("Yorum: ΔT > 0, cisim ısı aldı.\n");
    free(Q);
}

void sicaklikDegisimi(const char **adlar, const double *c,
                      const double *Q, const double *m)
{
    double *dT = sonucAyir();
    int i;
    if (dT == NULL) return;

    for (i = 0; i < N; i++)
        *(dT + i) = *Q / (*m * *(c + i));

    printf("Girdiler : Q = %g J, m = %g kg\n", *Q, *m);
    sonuclariYazdir(adlar, dT, "ΔT", "°C");
    printf("Yorum: Özgül ısısı küçük olan malzemenin sıcaklığı daha çok değişir.\n");
    free(dT);
}

void kutleOlcumu(const char **adlar, const double *rho, const double *V)
{
    double *m = sonucAyir();
    int i;
    if (m == NULL) return;

    for (i = 0; i < N; i++)
        *(m + i) = *(rho + i) * *V;

    printf("Girdiler : V = %g m³\n", *V);
    sonuclariYazdir(adlar, m, "m", "kg");
    printf("Yorum: Aynı hacimde özkütlesi büyük olan malzeme daha ağırdır.\n");
    free(m);
}

void isiSigasi(const char **adlar, const double *rho,
               const double *c, const double *V)
{
    double *C = sonucAyir();
    int i;
    if (C == NULL) return;

    for (i = 0; i < N; i++) {
        double kutle = *(rho + i) * *V;
        *(C + i) = kutle * *(c + i);
    }

    printf("Girdiler : V = %g m³\n", *V);
    sonuclariYazdir(adlar, C, "C", "J/K");
    printf("Yorum: C, numuneyi 1 K ısıtmak için gereken ısıdır.\n");
    free(C);
}

void boycaUzama(const char **adlar, const double *alfa,
                const double *L0, const double *dT)
{
    double *dL = sonucAyir();   /* mm */
    int i;
    if (dL == NULL) return;

    for (i = 0; i < N; i++)
        *(dL + i) = *L0 * *(alfa + i) * *dT * 1000.0;

    printf("Girdiler : L0 = %g m, ΔT = %g °C\n", *L0, *dT);
    printf("------------------------------------\n");
    for (i = 0; i < N; i++) {
        adYazdir(*(adlar + i));
        printf(": ΔL = %.2f mm, L = %.6f m\n",
               *(dL + i), *L0 + *(dL + i) / 1000.0);
    }
    ozetYazdir(adlar, dL, "mm");
    printf("Yorum: Pozitif ΔL uzama, negatif ΔL kısalma demektir.\n");
    free(dL);
}

void hacimGenlesmesi(const char **adlar, const double *alfa,
                     const double *V0, const double *dT)
{
    double *dV = sonucAyir();   /* cm^3 */
    int i;
    if (dV == NULL) return;

    for (i = 0; i < N; i++)
        *(dV + i) = *V0 * (3.0 * *(alfa + i)) * *dT * 1.0e6;

    printf("Girdiler : V0 = %g m³, ΔT = %g °C\n", *V0, *dT);
    sonuclariYazdir(adlar, dV, "ΔV", "cm³");
    printf("Yorum: Pozitif ΔV genleşme, negatif ΔV büzülme demektir.\n");
    free(dV);
}

void isiIletimi(const char **adlar, const double *k, const double *A,
                const double *d, const double *T1, const double *T2)
{
    double *P = sonucAyir();
    int i;
    if (P == NULL) return;

    for (i = 0; i < N; i++)
        *(P + i) = *(k + i) * *A * (*T1 - *T2) / *d;

    printf("Girdiler : A = %g m², d = %g m, T1 = %g °C, T2 = %g °C\n",
           *A, *d, *T1, *T2);
    sonuclariYazdir(adlar, P, "P", "W");
    if (*T1 > *T2)
        printf("Yorum: Isı T1 tarafından T2 tarafına akar.\n");
    else if (*T1 < *T2)
        printf("Yorum: P negatif; ısı T2 tarafından T1 tarafına akar.\n");
    else
        printf("Yorum: Sıcaklık farkı yok, ısı akışı olmaz.\n");
    free(P);
}

void isiticiSuresi(const char **adlar, const double *c, const double *m,
                   const double *dT, const double *P)
{
    double *t = sonucAyir();
    int i;
    if (t == NULL) return;

    for (i = 0; i < N; i++)
        *(t + i) = *m * *(c + i) * *dT / *P;

    printf("Girdiler : m = %g kg, ΔT = %g °C, P = %g W\n", *m, *dT, *P);
    printf("------------------------------------\n");
    for (i = 0; i < N; i++) {
        long long toplam = (long long)(*(t + i) + 0.5);
        adYazdir(*(adlar + i));
        printf(": t = %.2f s (%lld:%02lld dk:sn)\n",
               *(t + i), toplam / 60, toplam % 60);
    }
    ozetYazdir(adlar, t, "s");
    printf("Yorum: m·c büyüdükçe ısıtma süresi uzar.\n");
    free(t);
}

void isilDenge(const char **adlar, const double *c, const double *m1,
               const double *T1, const double *m2, const double *T2)
{
    double *Tson = sonucAyir();
    int i;
    if (Tson == NULL) return;

    for (i = 0; i < N; i++)
        *(Tson + i) = (*m1 * *(c + i) * *T1 + *m2 * C_SU * *T2)
                    / (*m1 * *(c + i) + *m2 * C_SU);

    printf("Girdiler : m1 = %g kg, T1 = %g °C, m2 = %g kg, T2 = %g °C\n",
           *m1, *T1, *m2, *T2);
    sonuclariYazdir(adlar, Tson, "T_son", "°C");
    if (*T1 == *T2 || *m1 == 0 || *m2 == 0)
        printf("Yorum: Isı alışverişi olmadı.\n");
    else if (*T1 > *T2)
        printf("Yorum: Malzeme ısı verdi, su ısı aldı.\n");
    else
        printf("Yorum: Malzeme ısı aldı, su ısı verdi.\n");
    free(Tson);
}

/* ---------- Menu ---------- */
void menuYazdir(void)
{
    printf("\n----------- DENEY MENÜSÜ -----------\n"
           "1. Isı Miktarı\n"
           "2. Sıcaklık Değişimi\n"
           "3. Kütle Ölçümü\n"
           "4. Isı Sığası\n"
           "5. Boyca Uzama\n"
           "6. Hacimce Genleşme\n"
           "7. Isı İletimi\n"
           "8. Isıtıcı Süresi\n"
           "9. Isıl Denge (Kalorimetre)\n"
           "0. Çıkış\n");
}

int secimOku(void)
{
    char satir[100];
    char fazla;
    int secim;

    while (1) {
        printf("Seçiminiz: ");
        satirOku(satir, sizeof(satir));
        if (sscanf(satir, "%d %c", &secim, &fazla) == 1 &&
            secim >= 0 && secim <= 9)
            return secim;
        printf("UYARI: Menü dışı seçim! 0-9 arasında giriniz.\n");
    }
}

int main(void)
{
    const char *malzemeler[N] = {"Alüminyum", "Bakır", "Demir", "Gümüş",
                                 "Altın", "Kurşun", "Titanyum", "Cam"};
    const double ozgulIsi[N] = {900, 385, 450, 235, 129, 128, 523, 840};
    const double ozkutle[N]  = {2700, 8960, 7870, 10490, 19300, 11340, 4510, 2500};
    const double uzama[N]    = {23e-6, 17e-6, 12e-6, 19e-6, 14e-6, 29e-6, 8.6e-6, 9e-6};
    const double iletken[N]  = {237, 401, 80, 429, 318, 35, 22, 1.0};
    const char *deneyler[10] = {"", "Isı Miktarı", "Sıcaklık Değişimi",
        "Kütle Ölçümü", "Isı Sığası", "Boyca Uzama", "Hacimce Genleşme",
        "Isı İletimi", "Isıtıcı Süresi", "Isıl Denge (Kalorimetre)"};
    char muhendis[100], sicil[50];
    int secim, sayac = 0;
    double a, b, d, e;   /* kullanici girdileri */

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    printf("Mühendis adı soyadı : ");
    satirOku(muhendis, sizeof(muhendis));
    printf("Laboratuvar sicil no: ");
    satirOku(sicil, sizeof(sicil));

    while (1) {
        menuYazdir();
        secim = secimOku();
        if (secim == 0)
            break;
        tutanakBasligi(muhendis, sicil, secim, *(deneyler + secim));

        switch (secim) {
        case 1:
            pozitifOku("Kütle m (kg): ", &a);
            sayiOku("Sıcaklık değişimi ΔT (°C): ", &b);
            isiMiktari(malzemeler, ozgulIsi, &a, &b);
            break;
        case 2:
            sayiOku("Verilen ısı Q (J): ", &a);
            sifirsizOku("Kütle m (kg): ", &b);
            sicaklikDegisimi(malzemeler, ozgulIsi, &a, &b);
            break;
        case 3:
            pozitifOku("Hacim V (m³): ", &a);
            kutleOlcumu(malzemeler, ozkutle, &a);
            break;
        case 4:
            pozitifOku("Hacim V (m³): ", &a);
            isiSigasi(malzemeler, ozkutle, ozgulIsi, &a);
            break;
        case 5:
            pozitifOku("İlk boy L0 (m): ", &a);
            sayiOku("Sıcaklık değişimi ΔT (°C): ", &b);
            boycaUzama(malzemeler, uzama, &a, &b);
            break;
        case 6:
            pozitifOku("İlk hacim V0 (m³): ", &a);
            sayiOku("Sıcaklık değişimi ΔT (°C): ", &b);
            hacimGenlesmesi(malzemeler, uzama, &a, &b);
            break;
        case 7:
            pozitifOku("Alan A (m²): ", &a);
            sifirsizOku("Kalınlık d (m): ", &b);
            sayiOku("Sıcak taraf T1 (°C): ", &d);
            sayiOku("Soğuk taraf T2 (°C): ", &e);
            isiIletimi(malzemeler, iletken, &a, &b, &d, &e);
            break;
        case 8:
            pozitifOku("Kütle m (kg): ", &a);
            sayiOku("Sıcaklık artışı ΔT (°C): ", &b);
            while (b < 0) {
                printf("UYARI: Isıtıcı soğutamaz, ΔT negatif olamaz.\n");
                sayiOku("Sıcaklık artışı ΔT (°C): ", &b);
            }
            sifirsizOku("Isıtıcı gücü P (W): ", &d);
            isiticiSuresi(malzemeler, ozgulIsi, &a, &b, &d);
            break;
        case 9:
            while (1) {
                pozitifOku("Malzeme kütlesi m1 (kg): ", &a);
                sayiOku("Malzeme sıcaklığı T1 (°C): ", &b);
                pozitifOku("Su kütlesi m2 (kg): ", &d);
                sayiOku("Su sıcaklığı T2 (°C): ", &e);
                if (a != 0 || d != 0)
                    break;
                printf("UYARI: m1 ve m2 birlikte sıfır olamaz.\n");
            }
            isilDenge(malzemeler, ozgulIsi, &a, &b, &d, &e);
            break;
        }
        sayac++;
    }

    printf("\n========== OTURUM ÖZETİ ==========\n");
    printf("Mühendis : %s (Sicil: %s)\n", muhendis, sicil);
    printf("Yapılan deney sayısı: %d\n", sayac);
    return 0;
}
