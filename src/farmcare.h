#ifndef FARMCARE_H
#define FARMCARE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BATAS_STOK_MINIMUM 50.0
#define JUMLAH_BULAN 12

/* Enum sebagai tag penanda anggota union NilaiBiaya yang sedang aktif */
typedef enum {
    BIAYA_BIBIT = 1,
    BIAYA_PUPUK = 2,
    BIAYA_TENAGA_KERJA = 3,
    BIAYA_PESTISIDA = 4,
    BIAYA_SEWA_ALAT = 5,
    BIAYA_LAINNYA = 6
} JenisBiaya;

/* Union untuk menyimpan kuantitas atau nominal biaya sesuai jenisnya */
typedef union {
    double biaya_rupiah;      /* aktif untuk BIAYA_SEWA_ALAT, BIAYA_LAINNYA */
    int jumlah_hari_kerja;    /* aktif untuk BIAYA_TENAGA_KERJA */
    double jumlah_barang;     /* aktif untuk BIAYA_BIBIT, BIAYA_PUPUK, BIAYA_PESTISIDA */
} NilaiBiaya;

typedef enum {
    DIST_DIPROSES = 1,
    DIST_DIKIRIM = 2,
    DIST_SELESAI = 3
} StatusDistribusi;

typedef enum {
    AKSI_TAMBAH_PANEN = 1,
    AKSI_UBAH_HARGA = 2,
    AKSI_PENJUALAN = 3,
    AKSI_DISTRIBUSI = 4
} JenisAksi;

typedef struct {
    int id;
    char nama[50];
    char kategori[30];
    char satuan[15];
    double harga_jual;
    double stok;
    char catatan[60];
} Tanaman;

typedef struct {
    int id_panen;
    int id_tanaman;
    char tanggal[15]; /* Format: DD-MM-YYYY */
    double jumlah_panen;
    char kualitas[20];
    char lokasi[40];
} DataPanen;

typedef struct {
    int id_biaya;
    int id_tanaman;
    char tanggal[15];
    JenisBiaya jenis;
    NilaiBiaya detail;
    double tarif_satuan; /* Harga per satuan atau upah harian */
    double total_biaya;
    char keterangan[50];
} BiayaProduksi;

typedef struct {
    int id_transaksi;
    int id_tanaman;
    char nama_pembeli[50];
    char tanggal[15];
    double jumlah;
    double harga_satuan;
    double total_penjualan;
} TransaksiPenjualan;

typedef struct {
    int id_distribusi;
    int id_transaksi; /* 0 jika pengiriman langsung tanpa transaksi penjualan sebelumnya */
    int id_tanaman;
    char tujuan[50];
    char penerima[50];
    char tanggal[15];
    double jumlah;
    double biaya_distribusi;
    StatusDistribusi status;
    int sudah_potong_stok; /* 1 jika stok sudah dikurangi, 0 jika belum */
} Distribusi;

typedef struct {
    int id_tanaman;
    char tanggal[15];
    char keterangan[40];
    double perubahan;
    double stok_sesudah;
} LogStok;

/* Node Linked List */
typedef struct NodeTanaman {
    Tanaman data;
    struct NodeTanaman *next;
} NodeTanaman;

typedef struct NodePanen {
    DataPanen data;
    struct NodePanen *next;
} NodePanen;

typedef struct NodeBiaya {
    BiayaProduksi data;
    struct NodeBiaya *next;
} NodeBiaya;

typedef struct NodePenjualan {
    TransaksiPenjualan data;
    struct NodePenjualan *next;
} NodePenjualan;

typedef struct NodeDistribusi {
    Distribusi data;
    struct NodeDistribusi *next;
} NodeDistribusi;

typedef struct NodeLogStok {
    LogStok data;
    struct NodeLogStok *next;
} NodeLogStok;

/* Node Stack (LIFO) untuk riwayat tindakan dan fitur undo */
typedef struct NodeRiwayat {
    char deskripsi[120];
    JenisAksi jenis_aksi;
    int id_target;
    int id_tanaman;
    double nilai_lama;
    double jumlah_perubahan;
    int flag_ekstra;
    struct NodeRiwayat *next;
} NodeRiwayat;

/* Penampung seluruh state aplikasi */
typedef struct {
    NodeTanaman *head_tanaman;
    NodePanen *head_panen;
    NodeBiaya *head_biaya;
    NodePenjualan *head_penjualan;
    NodeDistribusi *head_distribusi;
    NodeLogStok *head_log_stok;
    NodeRiwayat *top_riwayat;

    int next_id_tanaman;
    int next_id_panen;
    int next_id_biaya;
    int next_id_transaksi;
    int next_id_distribusi;
    int ada_perubahan;
} SistemFarmCare;

/* Utilitas input & format */
void bacaBaris(const char *prompt, char *buffer, int ukuran);
int bacaInt(const char *prompt);
double bacaDouble(const char *prompt);
int ambilBulanDariTanggal(const char *tanggal);
void formatRupiah(double nilai, char *out, int ukuran);
const char *namaJenisBiaya(JenisBiaya jenis);
const char *namaStatusDistribusi(StatusDistribusi status);

/* Modul Tanaman & Persediaan */
void menuKelolaTanaman(SistemFarmCare *sys);
void tambahTanaman(SistemFarmCare *sys);
void tampilkanDaftarTanaman(const SistemFarmCare *sys);
NodeTanaman *cariTanaman(NodeTanaman *head, int id);
void ubahTanaman(SistemFarmCare *sys);
void hapusTanaman(SistemFarmCare *sys);
void cariDanTampilkanTanaman(const SistemFarmCare *sys);
int tanamanPunyaRelasi(const SistemFarmCare *sys, int id_tanaman);

void menuHargaJual(SistemFarmCare *sys);
void menuPersediaan(const SistemFarmCare *sys);
void catatLogStok(SistemFarmCare *sys, int id_tanaman, const char *tanggal,
                  const char *ket, double perubahan, double stok_sesudah);

/* Modul Operasional (Panen, Biaya, Penjualan, Distribusi, Undo) */
void menuPanen(SistemFarmCare *sys);
void catatPanen(SistemFarmCare *sys);
void tampilkanRiwayatPanen(const SistemFarmCare *sys);
void rekapPanenBulanan(const SistemFarmCare *sys);

void menuBiayaProduksi(SistemFarmCare *sys);
void tambahBiaya(SistemFarmCare *sys);
void tampilkanRincianBiaya(const SistemFarmCare *sys);
double hitungTotalBiayaTanaman(const SistemFarmCare *sys, int id_tanaman);

void menuPenjualan(SistemFarmCare *sys);
void catatPenjualan(SistemFarmCare *sys);
void tampilkanPenjualan(const SistemFarmCare *sys);

void menuDistribusi(SistemFarmCare *sys);
void catatDistribusi(SistemFarmCare *sys);
void tampilkanDistribusi(const SistemFarmCare *sys);
void ubahStatusDistribusi(SistemFarmCare *sys);

void pushRiwayat(SistemFarmCare *sys, JenisAksi aksi, int id_target, int id_tanaman,
                 double nilai_lama, double jumlah_perubahan, int flag_ekstra,
                 const char *deskripsi);
void menuRiwayatUndo(SistemFarmCare *sys);
void undoTindakanTerakhir(SistemFarmCare *sys);

/* Modul Laporan, Dashboard & File Processing */
void tampilkanMenu(void);
void tampilkanDashboard(const SistemFarmCare *sys);
void hitungKeuntunganKomoditas(const SistemFarmCare *sys, int id_tanaman,
                               double *pendapatan, double *biaya_alokasi,
                               double *biaya_dist, double *keuntungan);
void tampilkanLaporan(const SistemFarmCare *sys);
int simpanData(SistemFarmCare *sys, const char *folder);
void muatData(SistemFarmCare *sys, const char *folder);
void bebaskanMemori(SistemFarmCare *sys);

#endif
