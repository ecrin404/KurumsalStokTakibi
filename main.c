#include <stdio.h>
#include <stdlib.h>
#include <time.h> 

#define KRITIK_STOK_LIMITI 5 

// --- YAPILAR ---
typedef struct {
    char barkod[50];
    char ad[100];
    int stokAdedi;
    float alisFiyati;
    float satisFiyati;
} Urun;

// --- FONKSIYON PROTOTIPLERI ---
int  sistemGirisKontrolu();
void menuGoster();

// Urun Islemleri
void urunEkle(Urun **depo, int *urunSayisi, int *kapasite);
void urunGuncelle(Urun *depo, int urunSayisi);
void satisYap(Urun *depo, int urunSayisi); // Guncellendi
void urunSil(Urun *depo, int *urunSayisi);
void urunBul(Urun *depo, int urunSayisi);
void urunleriSirala(Urun *depo, int urunSayisi);

// Raporlar
void finansalRapor(Urun *depo, int urunSayisi);
void yoneticiOzeti(Urun *depo, int urunSayisi);
void satisGecmisiGoruntule();
void satisLogla(char *urunAdi, int adet, float satisTutari, float netKar, int ilkStok, int sonStok); 

// Dosya Islemleri
int  dosyadanYukle(Urun **depo, int *kapasite, int *urunSayisi);
int  dosyaKaydet(Urun *depo, int urunSayisi);
int  metinKarsilastir(char *s1, char *s2);
void bosluklariDuzelt(char *metin);

// --- MAIN ---
int main() {
    srand(time(NULL)); 

    if (sistemGirisKontrolu() == 0) return 0;

    Urun *depo = NULL;
    int kapasite = 0;
    int urunSayisi = 0;
    int secim;

    printf("\n[SISTEM] Veritabani yukleniyor...\n");

    if (dosyadanYukle(&depo, &kapasite, &urunSayisi) == 0) {
        printf("[BILGI] Yeni depo kurulumu.\nBaslangic kapasitesi: ");
        do {
            scanf("%d", &kapasite);
            if(kapasite <= 0) printf("Lutfen pozitif bir sayi giriniz: ");
        } while(kapasite <= 0);

        depo = (Urun*) malloc(kapasite * sizeof(Urun));
        if (!depo) return 1;
    } else {
        printf("[BILGI] %d adet urun yuklendi.\n", urunSayisi);
    }

    do {
        menuGoster();
        scanf("%d", &secim);

        switch(secim) {
            case 1: urunEkle(&depo, &urunSayisi, &kapasite); break;
            case 2: urunGuncelle(depo, urunSayisi); break;
            case 3: satisYap(depo, urunSayisi); break;
            case 4: finansalRapor(depo, urunSayisi); break;
            case 5: yoneticiOzeti(depo, urunSayisi); break;
            case 6: satisGecmisiGoruntule(); break;
            case 7: urunBul(depo, urunSayisi); break;
            case 8: urunleriSirala(depo, urunSayisi); break;
            case 9: urunSil(depo, &urunSayisi); break;
            case 10: 
                if (dosyaKaydet(depo, urunSayisi)) 
                    printf("[BASARILI] Kaydedildi ve cikiliyor.\n");
                else 
                    printf("[HATA] Kayit basarisiz!\n");
                break;
            case 0: printf("Kaydetmeden cikiliyor.\n"); break;
            default: printf("Gecersiz secim!\n");
        }
    } while (secim != 10 && secim != 0);

    if (depo != NULL) free(depo);
    return 0;
}

// --- FONKSIYON DETAYLARI ---

void satisYap(Urun *depo, int urunSayisi) {
    char barkod[50];
    printf("Barkod: "); scanf("%49s", barkod);

    for(int i=0; i<urunSayisi; i++) {
        if(metinKarsilastir(depo[i].barkod, barkod) == 0) {
            printf("\n--- URUN BULUNDU ---\n");
            printf("Ad:    %s\n", depo[i].ad);
            printf("Fiyat: %.2f TL\n", depo[i].satisFiyati);
            printf("STOK:  %d Adet (Mevcut)\n", depo[i].stokAdedi);
            printf("--------------------\n");

            int adet;
            do { 
                printf("Satis Adedi: "); scanf("%d", &adet); 
                if(adet <= 0) printf("Gecersiz adet!\n");
            } while(adet <= 0);

            if(adet <= depo[i].stokAdedi) {
                // Satis oncesi stogu hafizaya al
                int ilkStok = depo[i].stokAdedi;

                // Stoktan dus
                depo[i].stokAdedi -= adet;
                
                // Satis sonrasi stok (zaten guncellendi, net olsun diye degiskene atadim)
                int sonStok = depo[i].stokAdedi;

                float satisTutari = adet * depo[i].satisFiyati;
                float netKar = (depo[i].satisFiyati - depo[i].alisFiyati) * adet;

                printf("\n>>> SATIS OZETI <<<\n");
                printf("SATIS TUTARI: %.2f TL\n", satisTutari); 
                printf("NET KAR:      %.2f TL\n", netKar);
                printf("KALAN STOK:   %d Adet\n", sonStok); // Ekrana da kalan stogu yazdik
                
                // Log fonksiyonuna stok bilgilerini de gonderiyoruz
                satisLogla(depo[i].ad, adet, satisTutari, netKar, ilkStok, sonStok);

                if(depo[i].stokAdedi < KRITIK_STOK_LIMITI) printf("!!! KRITIK STOK !!!\n");
            
            } else printf("Yetersiz Stok! (Elinizde sadece %d tane var)\n", depo[i].stokAdedi);
            return;
        }
    }
    printf("Bulunamadi.\n");
}

void satisLogla(char *urunAdi, int adet, float satisTutari, float netKar, int ilkStok, int sonStok) {
    int dosyaVarMi = 0;
    FILE *kontrol = fopen("SatisGecmisi.txt", "r");
    if (kontrol) { dosyaVarMi = 1; fclose(kontrol); }

    FILE *fp = fopen("SatisGecmisi.txt", "a");
    if (!fp) return;

    if (!dosyaVarMi) {
        fprintf(fp, "----------------------------------------------------------------------------------------------------------------------\n");
        fprintf(fp, "%-18s | %-20s | %-5s | %-12s | %-12s | %-8s | %-8s\n", 
                "TARIH", "URUN", "ADET", "TUTAR", "NET KAR", "ILK STOK", "KALAN");
        fprintf(fp, "----------------------------------------------------------------------------------------------------------------------\n");
    }

    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char tarih[30];
    sprintf(tarih, "%04d-%02d-%02d %02d:%02d", 
            tm->tm_year+1900, tm->tm_mon+1, tm->tm_mday, tm->tm_hour, tm->tm_min);

    fprintf(fp, "%-18s | %-20s | %-5d | %-12.2f | %-12.2f | %-8d | %-8d\n", 
            tarih, urunAdi, adet, satisTutari, netKar, ilkStok, sonStok);
    fclose(fp);
}

// Urun Islemleri Detaylari

void urunEkle(Urun **depo, int *urunSayisi, int *kapasite) {
    if (*urunSayisi >= *kapasite) {
        int yeniKap = (*kapasite == 0) ? 10 : (*kapasite * 2);
        Urun *temp = (Urun*) realloc(*depo, yeniKap * sizeof(Urun));
        if (temp) { *depo = temp; *kapasite = yeniKap; } else return;
    }
    Urun *yeni = (*depo) + *urunSayisi;
    printf("\n--- URUN EKLE ---\n");
    printf("Barkod ('0' Otomatik): "); scanf("%49s", yeni->barkod);
    if(metinKarsilastir(yeni->barkod, "0")==0) {
        sprintf(yeni->barkod, "AUTO-%d", rand()%9000+1000);
        printf("Atanan Barkod: %s\n", yeni->barkod);
    }
    printf("Ad: "); scanf(" %99[^\n]", yeni->ad); bosluklariDuzelt(yeni->ad);
    do { printf("Stok: "); scanf("%d", &yeni->stokAdedi); if(yeni->stokAdedi < 0) printf("Negatif olamaz!\n"); } while(yeni->stokAdedi < 0);
    do { printf("Alis Fiyati: "); scanf("%f", &yeni->alisFiyati); if(yeni->alisFiyati < 0) printf("Negatif olamaz!\n"); } while(yeni->alisFiyati < 0);
    do { printf("Satis Fiyati: "); scanf("%f", &yeni->satisFiyati); if(yeni->satisFiyati < 0) printf("Negatif olamaz!\n"); } while(yeni->satisFiyati < 0);
    (*urunSayisi)++; printf("Urun eklendi.\n");
}

void urunGuncelle(Urun *depo, int urunSayisi) {
    char barkod[50]; printf("\nGuncellenecek Barkod: "); scanf("%49s", barkod);
    for(int i=0; i<urunSayisi; i++) {
        if(metinKarsilastir(depo[i].barkod, barkod) == 0) {
            printf("Yeni Ad (Eski: %s): ", depo[i].ad); scanf(" %99[^\n]", depo[i].ad); bosluklariDuzelt(depo[i].ad);
            do { printf("Yeni Alis: "); scanf("%f", &depo[i].alisFiyati); } while(depo[i].alisFiyati < 0);
            do { printf("Yeni Satis: "); scanf("%f", &depo[i].satisFiyati); } while(depo[i].satisFiyati < 0);
            do { printf("Guncel Stok: "); scanf("%d", &depo[i].stokAdedi); } while(depo[i].stokAdedi < 0);
            printf("Guncellendi.\n"); return;
        }
    } printf("Bulunamadi.\n");
}

void finansalRapor(Urun *depo, int urunSayisi) {
    float topMaliyet = 0, topBeklenenKar = 0;
    printf("\n%-12s %-18s %-5s %-10s %-10s\n", "BARKOD", "AD", "STOK", "BIRIM.KAR", "TOP.KAR");
    printf("----------------------------------------------------------------\n");
    for(int i=0; i<urunSayisi; i++) {
        float birimKar = depo[i].satisFiyati - depo[i].alisFiyati;
        float urunTopKar = birimKar * depo[i].stokAdedi;
        topMaliyet += depo[i].alisFiyati * depo[i].stokAdedi;
        topBeklenenKar += urunTopKar;
        printf("%-12s %-18s %-5d %-10.2f %-10.2f\n", depo[i].barkod, depo[i].ad, depo[i].stokAdedi, birimKar, urunTopKar);
    }
    printf("----------------------------------------------------------------\n");
    printf("TOPLAM STOK MALIYETI: %.2f TL\nTOPLAM BEKLENEN KAR:  %.2f TL\n", topMaliyet, topBeklenenKar);
}

void yoneticiOzeti(Urun *depo, int urunSayisi) {
    float maliyet=0, kar=0; int kritik=0;
    for(int i=0;i<urunSayisi;i++){
        maliyet+=depo[i].alisFiyati*depo[i].stokAdedi;
        kar+=(depo[i].satisFiyati-depo[i].alisFiyati)*depo[i].stokAdedi;
        if(depo[i].stokAdedi < KRITIK_STOK_LIMITI) kritik++;
    }
    printf("\n--- YONETICI OZETI ---\nToplam Stok Maliyeti: %.2f TL\nHedef Net Kar:        %.2f TL\nKritik Urun:          %d Adet\n", maliyet, kar, kritik);
}

void menuGoster() {
    printf("\n--- ANA MENU ---\n1.  Urun Ekle\n2.  Urun Guncelle\n3.  Satis Yap\n4.  Finansal Rapor\n5.  Yonetici Ozeti\n6.  Satis Gecmisi\n7.  Ara\n8.  Sirala\n9.  Sil\n10. Kaydet ve Cik\n0.  Cikis\nSecim: ");
}

void urunBul(Urun *depo, int urunSayisi){
    int t; printf("1.Barkod\n2.Isim\nSecim: "); scanf("%d",&t); char ar[100];
    if(t==2) scanf(" %99[^\n]", ar); else scanf("%49s", ar);
    if(t==2) bosluklariDuzelt(ar);
    for(int i=0;i<urunSayisi;i++){
        int ok=0; if(t==1 && metinKarsilastir(depo[i].barkod,ar)==0) ok=1;
        if(t==2 && metinKarsilastir(depo[i].ad,ar)==0) ok=1;
        if(ok){printf("Bulundu: %s Stok: %d Fiyat: %.2f\n", depo[i].ad, depo[i].stokAdedi, depo[i].satisFiyati); return;}
    } printf("Yok.\n");
}

int dosyadanYukle(Urun **depo, int *kapasite, int *urunSayisi){
    FILE *fp=fopen("Envanter.csv","r"); if(!fp) return 0;
    *kapasite=100; *depo=(Urun*)malloc(*kapasite*sizeof(Urun));
    char buf[255]; fscanf(fp,"%s",buf); int i=0;
    while(fscanf(fp,"%49[^;];%99[^;];%d;%f;%f\n", (*depo)[i].barkod, (*depo)[i].ad, &(*depo)[i].stokAdedi, &(*depo)[i].alisFiyati, &(*depo)[i].satisFiyati)!=EOF){
        i++; if(i>=*kapasite){*kapasite*=2; *depo=(Urun*)realloc(*depo,*kapasite*sizeof(Urun));}
    } *urunSayisi=i; fclose(fp); return 1;
}

int dosyaKaydet(Urun *depo, int urunSayisi){
    FILE *fp=fopen("Envanter.csv","w"); if(!fp) return 0;
    fprintf(fp,"BARKOD;AD;STOK;ALIS;SATIS\n");
    for(int i=0;i<urunSayisi;i++) fprintf(fp,"%s;%s;%d;%.2f;%.2f\n", depo[i].barkod, depo[i].ad, depo[i].stokAdedi, depo[i].alisFiyati, depo[i].satisFiyati);
    fclose(fp); return 1;
}

void urunleriSirala(Urun *depo, int urunSayisi) {
    int t; printf("1.Fiyat\n2.Isim\nSecim: "); scanf("%d", &t); Urun tmp;
    for(int i=0;i<urunSayisi-1;i++) for(int j=0;j<urunSayisi-i-1;j++){
        int d=0; if(t==1){if(depo[j].satisFiyati<depo[j+1].satisFiyati)d=1;} else {if(metinKarsilastir(depo[j].ad,depo[j+1].ad)>0)d=1;}
        if(d){tmp=depo[j]; depo[j]=depo[j+1]; depo[j+1]=tmp;}
    } printf("Siralandi.\n");
}

void urunSil(Urun *depo, int *urunSayisi){
    char b[50]; printf("Barkod: "); scanf("%49s",b); int idx=-1;
    for(int i=0;i<*urunSayisi;i++) if(metinKarsilastir(depo[i].barkod,b)==0) idx=i;
    if(idx==-1){printf("Yok.\n"); return;}
    for(int i=idx;i<*urunSayisi-1;i++) depo[i]=depo[i+1]; (*urunSayisi)--; printf("Silindi.\n");
}

int sistemGirisKontrolu(){
    FILE *fp=fopen("security.config","r"); char g[50],k[50];
    if(!fp){printf("--- ILK KURULUM ---\nYeni Sifre: "); scanf("%49s",g); fp=fopen("security.config","w"); fprintf(fp,"%s",g); fclose(fp); return 1;}
    fscanf(fp,"%s",k); fclose(fp); printf("--- GIRIS ---\nSifre: "); scanf("%49s",g); return (metinKarsilastir(g,k)==0);
}

void satisGecmisiGoruntule() {
    FILE *fp = fopen("SatisGecmisi.txt", "r");
    char buf[255];
    if (!fp) { printf("Kayit yok.\n"); return; }
    printf("\n--- GECMIS SATISLAR ---\n");
    while (fgets(buf, sizeof(buf), fp)) printf("%s", buf);
    fclose(fp);
}

void bosluklariDuzelt(char *metin){while(*metin){if(*metin==' ')*metin='_'; metin++;}}
int metinKarsilastir(char *s1, char *s2){while(*s1 && (*s1==*s2)){s1++;s2++;} return *(unsigned char*)s1-*(unsigned char*)s2;}