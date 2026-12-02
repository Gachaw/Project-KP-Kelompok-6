# FarmCare (EcoCare) - Sistem Pengelolaan Hasil Panen dan Distribusi Pertanian

Aplikasi console berbahasa C untuk mengelola data tanaman, hasil panen, persediaan, biaya produksi, harga jual, transaksi penjualan, distribusi, laporan keuntungan, serta riwayat tindakan (Undo).

## Struktur Folder
- `src/` : Berisi source code program C (`farmcare.h`, `main.c`, `tanaman.c`, `operasional.c`, `laporan_file.c`).
- `test/` : Berisi data uji (`data_tanaman.txt`, `data_panen.txt`, `data_biaya.txt`, `data_penjualan.txt`, `data_distribusi.txt`).
- `doc/` : Berisi dokumentasi program dan panduan penggunaan (`README.md`).

## Cara Kompilasi dan Menjalankan Program
Pastikan compiler C (`gcc`) sudah terpasang. Dari direktori utama `farmcare/`:

```bash
gcc -Wall -Wextra src/main.c src/tanaman.c src/operasional.c src/laporan_file.c -o farmcare
```

Jalankan dengan folder data default (direktori aktif):
```bash
./farmcare
```

Atau jalankan langsung menggunakan data uji di folder `test/`:
```bash
./farmcare test
```

## Penjelasan File Source Code
1. `src/farmcare.h`: Deklarasi `enum`, `union`, `struct`, node linked list, node stack, serta prototipe seluruh fungsi.
2. `src/main.c`: Fungsi `main()`, inisialisasi sistem, pemuatan data awal dari file, serta perulangan menu utama 1-12.
3. `src/tanaman.c`: Pengelolaan data tanaman (F01-F03), pengaturan harga jual (F08), pengecekan persediaan & log perubahan stok (F05), serta fungsi bantu input/format.
4. `src/operasional.c`: Pencatatan hasil panen (F04) dan rekap 12 bulan, biaya produksi dengan `union` + `enum` tag (F06-F07), penjualan & validasi stok (F09-F11), distribusi & pencegahan potong stok ganda (F12-F13), serta stack LIFO untuk fitur Undo.
5. `src/laporan_file.c`: Dashboard, perhitungan estimasi keuntungan proporsional (F14), penyajian laporan (F15), simpan/muat data file `.txt`, serta pembebasan memori (`free`).

## Asumsi Perhitungan & Alokasi Biaya Produksi
- **Alokasi Biaya Produksi Proporsional:** Agar biaya produksi tidak dihitung berulang kali atau membebani transaksi yang belum terjual, biaya produksi dialokasikan berdasarkan rasio jumlah terjual terhadap total hasil panen komoditas tersebut:
  $$\text{Biaya Dialokasikan} = \left(\frac{\text{Total Terjual}}{\text{Total Panen}}\right) \times \text{Total Biaya Produksi}$$
  Jika produk dijual melebihi total panen (karena memakai stok awal), rasio dibatasi maksimal `1.0`.
- **Estimasi Keuntungan:**
  $$\text{Keuntungan} = \text{Total Pendapatan Penjualan} - \text{Biaya Produksi Dialokasikan} - \text{Total Biaya Distribusi}$$
- **Pencegahan Potong Stok Ganda:** Pengiriman yang ditautkan ke `ID Transaksi Penjualan` tidak mengurangi stok lagi karena stok sudah dipotong saat transaksi penjualan dicatat. Pengiriman langsung (`ID Transaksi = 0`) memotong stok tepat satu kali.

## Konsep Pemrograman C yang Diterapkan
- **Kondisional (`if`, `if-else`, `switch-case`):** Menu utama/submenu, validasi stok dan ID, klasifikasi status distribusi, klasifikasi Untung/Impas/Rugi, dan pengecekan tag `union`.
- **Perulangan (`for`, `while`, `do-while`):** Loop menu, validasi input berulang, penelusuran linked list, perhitungan rekap, dan pembebasan memori.
- **Array:** `rekap_bulan[12]` (indeks 0-11 untuk Januari-Desember) pada rekap panen dan `per_jenis[6]` untuk ringkasan komponen biaya produksi.
- **Function:** Lebih dari 8 fungsi modular di luar `main()`.
- **Pointer:** Pengubahan `struct` melalui pointer (`SistemFarmCare *sys`), pengembalian alamat node pencarian (`NodeTanaman *cariTanaman(...)`), dan parameter output (`hitungKeuntunganKomoditas`).
- **Struct:** `Tanaman`, `DataPanen`, `BiayaProduksi`, `TransaksiPenjualan`, `Distribusi`, `LogStok`, dan `SistemFarmCare`.
- **Union:** `NilaiBiaya` (`biaya_rupiah`, `jumlah_hari_kerja`, `jumlah_barang`) dengan enum penanda `JenisBiaya` agar hanya anggota yang aktif yang dibaca.
- **Linked List:** Singly linked list dinamis dengan `malloc()` dan `free()` untuk tanaman, panen, biaya, penjualan, distribusi, dan log stok.
- **Stack:** `NodeRiwayat` dengan prinsip LIFO (`pushRiwayat` dan `undoTindakanTerakhir`) untuk fitur Riwayat / Undo.
- **File Processing:** `fopen()`, `fprintf()`, `fgets()`, dan `fclose()` untuk 5 file data (`data_tanaman.txt`, `data_panen.txt`, `data_biaya.txt`, `data_penjualan.txt`, `data_distribusi.txt`).
