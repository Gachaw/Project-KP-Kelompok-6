#include "farmcare.h"

static NodePenjualan *cariPenjualan(NodePenjualan *head, int id_transaksi) {
    NodePenjualan *curr = head;
    while (curr != NULL) {
        if (curr->data.id_transaksi == id_transaksi) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static int transaksiSudahDidistribusikan(const NodeDistribusi *head, int id_transaksi) {
    const NodeDistribusi *curr = head;
    while (curr != NULL) {
        if (curr->data.id_transaksi == id_transaksi) {
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

static void hapusNodePanenById(SistemFarmCare *sys, int id_panen) {
    NodePanen *curr = sys->head_panen;
    NodePanen *prev = NULL;
    while (curr != NULL && curr->data.id_panen != id_panen) {
        prev = curr;
        curr = curr->next;
    }
    if (curr != NULL) {
        if (prev == NULL) sys->head_panen = curr->next;
        else prev->next = curr->next;
        free(curr);
    }
}

static void hapusNodePenjualanById(SistemFarmCare *sys, int id_transaksi) {
    NodePenjualan *curr = sys->head_penjualan;
    NodePenjualan *prev = NULL;
    while (curr != NULL && curr->data.id_transaksi != id_transaksi) {
        prev = curr;
        curr = curr->next;
    }
    if (curr != NULL) {
        if (prev == NULL) sys->head_penjualan = curr->next;
        else prev->next = curr->next;
        free(curr);
    }
}

static void hapusNodeDistribusiById(SistemFarmCare *sys, int id_distribusi) {
    NodeDistribusi *curr = sys->head_distribusi;
    NodeDistribusi *prev = NULL;
    while (curr != NULL && curr->data.id_distribusi != id_distribusi) {
        prev = curr;
        curr = curr->next;
    }
    if (curr != NULL) {
        if (prev == NULL) sys->head_distribusi = curr->next;
        else prev->next = curr->next;
        free(curr);
    }
}

/* ==================== PENCATATAN HASIL PANEN ==================== */

void catatPanen(SistemFarmCare *sys) {
    printf("\n--- Catat Hasil Panen ---\n");
    int id_tanaman = bacaInt("ID Tanaman          : ");
    NodeTanaman *tanaman = cariTanaman(sys->head_tanaman, id_tanaman);
    if (tanaman == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id_tanaman);
        return;
    }

    printf("Nama Komoditas      : %s\n", tanaman->data.nama);

    DataPanen p;
    memset(&p, 0, sizeof(DataPanen));
    p.id_panen = sys->next_id_panen++;
    p.id_tanaman = id_tanaman;

    bacaBaris("Tanggal Panen (DD-MM-YYYY): ", p.tanggal, sizeof(p.tanggal));
    do {
        char label[64];
        snprintf(label, sizeof(label), "Jumlah Panen (%s)  : ", tanaman->data.satuan);
        p.jumlah_panen = bacaDouble(label);
        if (p.jumlah_panen <= 0) {
            printf("Jumlah panen harus lebih besar dari 0.\n");
        }
    } while (p.jumlah_panen <= 0);

    bacaBaris("Kualitas / Grade    : ", p.kualitas, sizeof(p.kualitas));
    bacaBaris("Lokasi / Lahan      : ", p.lokasi, sizeof(p.lokasi));

    NodePanen *baru = (NodePanen *)malloc(sizeof(NodePanen));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    baru->data = p;
    baru->next = NULL;

    if (sys->head_panen == NULL) {
        sys->head_panen = baru;
    } else {
        NodePanen *curr = sys->head_panen;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    tanaman->data.stok += p.jumlah_panen;
    catatLogStok(sys, id_tanaman, p.tanggal, "Panen masuk", p.jumlah_panen, tanaman->data.stok);

    char ket[120];
    snprintf(ket, sizeof(ket), "Panen %s sejumlah %.2f %s",
             tanaman->data.nama, p.jumlah_panen, tanaman->data.satuan);
    pushRiwayat(sys, AKSI_TAMBAH_PANEN, p.id_panen, id_tanaman, 0.0, p.jumlah_panen, 0, ket);
    sys->ada_perubahan = 1;

    printf("\nPanen berhasil dicatat (ID Panen: %d).\n", p.id_panen);
    printf("Stok %s saat ini: %.2f %s\n",
           tanaman->data.nama, tanaman->data.stok, tanaman->data.satuan);
}

void tampilkanRiwayatPanen(const SistemFarmCare *sys) {
    printf("\n=== Riwayat Hasil Panen ===\n");
    if (sys->head_panen == NULL) {
        printf("Belum ada catatan panen.\n");
        return;
    }

    printf("%-5s %-5s %-16s %-12s %-10s %-12s %s\n",
           "ID", "IDTan", "Komoditas", "Tanggal", "Jumlah", "Kualitas", "Lokasi");
    printf("--------------------------------------------------------------------------------\n");

    const NodePanen *curr = sys->head_panen;
    while (curr != NULL) {
        NodeTanaman *t = cariTanaman(sys->head_tanaman, curr->data.id_tanaman);
        const char *nama = (t != NULL) ? t->data.nama : "Tidak diketahui";
        printf("%-5d %-5d %-16s %-12s %-10.2f %-12s %s\n",
               curr->data.id_panen, curr->data.id_tanaman, nama,
               curr->data.tanggal, curr->data.jumlah_panen,
               curr->data.kualitas, curr->data.lokasi);
        curr = curr->next;
    }
}

void rekapPanenBulanan(const SistemFarmCare *sys) {
    /* Array berukuran tetap untuk menampung total panen 12 bulan (indeks 0 = Jan .. 11 = Des) */
    double rekap_bulan[JUMLAH_BULAN] = {0.0};
    const char *nama_bulan[JUMLAH_BULAN] = {
        "Januari", "Februari", "Maret", "April", "Mei", "Juni",
        "Juli", "Agustus", "September", "Oktober", "November", "Desember"
    };

    const NodePanen *curr = sys->head_panen;
    while (curr != NULL) {
        int bulan = ambilBulanDariTanggal(curr->data.tanggal);
        if (bulan >= 1 && bulan <= 12) {
            rekap_bulan[bulan - 1] += curr->data.jumlah_panen;
        }
        curr = curr->next;
    }

    printf("\n=== Rekap Panen Per Bulan (12 Bulan) ===\n");
    for (int i = 0; i < JUMLAH_BULAN; i++) {
        printf("%-10s : %.2f\n", nama_bulan[i], rekap_bulan[i]);
    }

    printf("\n=== Rekap Panen Per Komoditas ===\n");
    const NodeTanaman *t = sys->head_tanaman;
    while (t != NULL) {
        double total = 0.0;
        const NodePanen *p = sys->head_panen;
        while (p != NULL) {
            if (p->data.id_tanaman == t->data.id) {
                total += p->data.jumlah_panen;
            }
            p = p->next;
        }
        printf("- %-18s : %.2f %s\n", t->data.nama, total, t->data.satuan);
        t = t->next;
    }
}

void menuPanen(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== PENCATATAN HASIL PANEN ===\n");
        printf("1. Input Hasil Panen\n");
        printf("2. Tampilkan Riwayat Panen\n");
        printf("3. Rekap Panen (Periode Bulan & Komoditas)\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        switch (pilih) {
            case 1: catatPanen(sys); break;
            case 2: tampilkanRiwayatPanen(sys); break;
            case 3: rekapPanenBulanan(sys); break;
            case 0: break;
            default: printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

/* ==================== BIAYA PRODUKSI (UNION + ENUM) ==================== */

void tambahBiaya(SistemFarmCare *sys) {
    printf("\n--- Catat Biaya Produksi ---\n");
    int id_tanaman = bacaInt("ID Tanaman          : ");
    NodeTanaman *tanaman = cariTanaman(sys->head_tanaman, id_tanaman);
    if (tanaman == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id_tanaman);
        return;
    }

    BiayaProduksi b;
    memset(&b, 0, sizeof(BiayaProduksi));
    b.id_biaya = sys->next_id_biaya++;
    b.id_tanaman = id_tanaman;

    bacaBaris("Tanggal (DD-MM-YYYY): ", b.tanggal, sizeof(b.tanggal));

    printf("Jenis Komponen Biaya:\n");
    printf("1. Bibit\n");
    printf("2. Pupuk\n");
    printf("3. Tenaga Kerja\n");
    printf("4. Pestisida\n");
    printf("5. Sewa Alat\n");
    printf("6. Lainnya\n");

    int j;
    do {
        j = bacaInt("Pilih jenis (1-6)   : ");
        if (j < 1 || j > 6) {
            printf("Pilihan jenis biaya tidak valid.\n");
        }
    } while (j < 1 || j > 6);
    b.jenis = (JenisBiaya)j;

    /* Mengisi anggota union sesuai tag JenisBiaya yang aktif */
    switch (b.jenis) {
        case BIAYA_BIBIT:
        case BIAYA_PUPUK:
        case BIAYA_PESTISIDA:
            do {
                b.detail.jumlah_barang = bacaDouble("Jumlah barang (unit/kg/ltr): ");
            } while (b.detail.jumlah_barang <= 0);
            do {
                b.tarif_satuan = bacaDouble("Harga per satuan (Rp)      : ");
            } while (b.tarif_satuan < 0);
            b.total_biaya = b.detail.jumlah_barang * b.tarif_satuan;
            break;

        case BIAYA_TENAGA_KERJA:
            do {
                b.detail.jumlah_hari_kerja = bacaInt("Jumlah hari kerja (HOK)    : ");
            } while (b.detail.jumlah_hari_kerja <= 0);
            do {
                b.tarif_satuan = bacaDouble("Upah per hari (Rp)         : ");
            } while (b.tarif_satuan < 0);
            b.total_biaya = b.detail.jumlah_hari_kerja * b.tarif_satuan;
            break;

        case BIAYA_SEWA_ALAT:
        case BIAYA_LAINNYA:
            do {
                b.detail.biaya_rupiah = bacaDouble("Nominal biaya (Rp)         : ");
            } while (b.detail.biaya_rupiah < 0);
            b.tarif_satuan = 1.0;
            b.total_biaya = b.detail.biaya_rupiah;
            break;
    }

    bacaBaris("Keterangan          : ", b.keterangan, sizeof(b.keterangan));

    NodeBiaya *baru = (NodeBiaya *)malloc(sizeof(NodeBiaya));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    baru->data = b;
    baru->next = NULL;

    if (sys->head_biaya == NULL) {
        sys->head_biaya = baru;
    } else {
        NodeBiaya *curr = sys->head_biaya;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    sys->ada_perubahan = 1;
    char rp[32];
    formatRupiah(b.total_biaya, rp, sizeof(rp));
    printf("Biaya %s untuk %s sebesar %s berhasil dicatat.\n",
           namaJenisBiaya(b.jenis), tanaman->data.nama, rp);
}

void tampilkanRincianBiaya(const SistemFarmCare *sys) {
    printf("\n=== Rincian Biaya Produksi ===\n");
    if (sys->head_biaya == NULL) {
        printf("Belum ada data biaya produksi.\n");
        return;
    }

    printf("%-4s %-15s %-12s %-14s %-18s %-14s %s\n",
           "ID", "Komoditas", "Tanggal", "Jenis", "Rincian", "Total", "Keterangan");
    printf("--------------------------------------------------------------------------------------------\n");

    const NodeBiaya *curr = sys->head_biaya;
    char rp[32], detail_str[32];
    while (curr != NULL) {
        NodeTanaman *t = cariTanaman(sys->head_tanaman, curr->data.id_tanaman);
        const char *nama = (t != NULL) ? t->data.nama : "Tidak diketahui";

        /* Hanya membaca anggota union yang aktif berdasarkan tag enum jenis */
        switch (curr->data.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_PUPUK:
            case BIAYA_PESTISIDA:
                snprintf(detail_str, sizeof(detail_str), "%.2f unit", curr->data.detail.jumlah_barang);
                break;
            case BIAYA_TENAGA_KERJA:
                snprintf(detail_str, sizeof(detail_str), "%d hari kerja", curr->data.detail.jumlah_hari_kerja);
                break;
            case BIAYA_SEWA_ALAT:
            case BIAYA_LAINNYA:
                snprintf(detail_str, sizeof(detail_str), "Langsung");
                break;
            default:
                snprintf(detail_str, sizeof(detail_str), "-");
                break;
        }

        formatRupiah(curr->data.total_biaya, rp, sizeof(rp));
        printf("%-4d %-15s %-12s %-14s %-18s %-14s %s\n",
               curr->data.id_biaya, nama, curr->data.tanggal,
               namaJenisBiaya(curr->data.jenis), detail_str, rp,
               curr->data.keterangan);
        curr = curr->next;
    }
}

double hitungTotalBiayaTanaman(const SistemFarmCare *sys, int id_tanaman) {
    double total = 0.0;
    const NodeBiaya *curr = sys->head_biaya;
    while (curr != NULL) {
        if (id_tanaman == 0 || curr->data.id_tanaman == id_tanaman) {
            total += curr->data.total_biaya;
        }
        curr = curr->next;
    }
    return total;
}

void menuBiayaProduksi(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== BIAYA PRODUKSI ===\n");
        printf("1. Input Biaya Produksi\n");
        printf("2. Tampilkan Rincian Biaya\n");
        printf("3. Hitung Total Biaya Produksi\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        if (pilih == 1) {
            tambahBiaya(sys);
        } else if (pilih == 2) {
            tampilkanRincianBiaya(sys);
        } else if (pilih == 3) {
            double per_jenis[6] = {0.0};
            const NodeBiaya *b = sys->head_biaya;
            while (b != NULL) {
                int idx = (int)b->data.jenis - 1;
                if (idx >= 0 && idx < 6) {
                    per_jenis[idx] += b->data.total_biaya;
                }
                b = b->next;
            }

            char rp[32];
            printf("\n--- Ringkasan Biaya Per Komponen ---\n");
            for (int i = 0; i < 6; i++) {
                formatRupiah(per_jenis[i], rp, sizeof(rp));
                printf("- %-14s : %s\n", namaJenisBiaya((JenisBiaya)(i + 1)), rp);
            }

            printf("\n--- Total Biaya Per Komoditas ---\n");
            const NodeTanaman *t = sys->head_tanaman;
            while (t != NULL) {
                double tot = hitungTotalBiayaTanaman(sys, t->data.id);
                formatRupiah(tot, rp, sizeof(rp));
                printf("- %-18s : %s\n", t->data.nama, rp);
                t = t->next;
            }

            formatRupiah(hitungTotalBiayaTanaman(sys, 0), rp, sizeof(rp));
            printf("Total Keseluruhan Biaya Produksi: %s\n", rp);
        } else if (pilih != 0) {
            printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

/* ==================== PENJUALAN ==================== */

void catatPenjualan(SistemFarmCare *sys) {
    printf("\n--- Catat Transaksi Penjualan ---\n");
    int id_tanaman = bacaInt("ID Tanaman          : ");
    NodeTanaman *tanaman = cariTanaman(sys->head_tanaman, id_tanaman);
    if (tanaman == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id_tanaman);
        return;
    }

    if (tanaman->data.harga_jual <= 0) {
        printf("Harga jual %s belum diatur (Rp 0). Silakan atur di menu Harga Jual terlebih dahulu.\n",
               tanaman->data.nama);
        return;
    }

    char rp_harga[32];
    formatRupiah(tanaman->data.harga_jual, rp_harga, sizeof(rp_harga));
    printf("Komoditas           : %s (Stok: %.2f %s | Harga: %s/%s)\n",
           tanaman->data.nama, tanaman->data.stok, tanaman->data.satuan,
           rp_harga, tanaman->data.satuan);

    TransaksiPenjualan tr;
    memset(&tr, 0, sizeof(TransaksiPenjualan));
    tr.id_transaksi = sys->next_id_transaksi++;
    tr.id_tanaman = id_tanaman;
    tr.harga_satuan = tanaman->data.harga_jual;

    bacaBaris("Nama Pembeli        : ", tr.nama_pembeli, sizeof(tr.nama_pembeli));
    bacaBaris("Tanggal (DD-MM-YYYY): ", tr.tanggal, sizeof(tr.tanggal));
    tr.jumlah = bacaDouble("Jumlah terjual      : ");

    if (tr.jumlah <= 0) {
        printf("Transaksi ditolak: jumlah terjual harus lebih besar dari 0.\n");
        sys->next_id_transaksi--;
        return;
    }

    if (tr.jumlah > tanaman->data.stok) {
        printf("Transaksi ditolak: stok tidak mencukupi (tersedia %.2f %s, diminta %.2f %s).\n",
               tanaman->data.stok, tanaman->data.satuan, tr.jumlah, tanaman->data.satuan);
        sys->next_id_transaksi--;
        return;
    }

    tr.total_penjualan = tr.jumlah * tr.harga_satuan;

    NodePenjualan *baru = (NodePenjualan *)malloc(sizeof(NodePenjualan));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        sys->next_id_transaksi--;
        return;
    }
    baru->data = tr;
    baru->next = NULL;

    if (sys->head_penjualan == NULL) {
        sys->head_penjualan = baru;
    } else {
        NodePenjualan *curr = sys->head_penjualan;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    double stok_sebelum = tanaman->data.stok;
    tanaman->data.stok -= tr.jumlah;
    double stok_sesudah = tanaman->data.stok;

    catatLogStok(sys, id_tanaman, tr.tanggal, "Penjualan keluar", -tr.jumlah, stok_sesudah);

    char ket[120];
    snprintf(ket, sizeof(ket), "Penjualan #%d %s ke %s (%.2f %s)",
             tr.id_transaksi, tanaman->data.nama, tr.nama_pembeli,
             tr.jumlah, tanaman->data.satuan);
    pushRiwayat(sys, AKSI_PENJUALAN, tr.id_transaksi, id_tanaman, 0.0, tr.jumlah, 0, ket);
    sys->ada_perubahan = 1;

    char rp_total[32];
    formatRupiah(tr.total_penjualan, rp_total, sizeof(rp_total));
    printf("\n--- Ringkasan Transaksi ---\n");
    printf("ID Transaksi   : %d\n", tr.id_transaksi);
    printf("Harga per %-4s : %s\n", tanaman->data.satuan, rp_harga);
    printf("Nilai penjualan: %s\n", rp_total);
    printf("Stok sebelum   : %.2f %s\n", stok_sebelum, tanaman->data.satuan);
    printf("Stok sesudah   : %.2f %s\n", stok_sesudah, tanaman->data.satuan);
    printf("Status         : Transaksi berhasil\n");
}

void tampilkanPenjualan(const SistemFarmCare *sys) {
    printf("\n=== Daftar Transaksi Penjualan ===\n");
    if (sys->head_penjualan == NULL) {
        printf("Belum ada transaksi penjualan.\n");
        return;
    }

    printf("%-4s %-12s %-16s %-16s %-10s %-14s %s\n",
           "ID", "Tanggal", "Komoditas", "Pembeli", "Jumlah", "Harga", "Total");
    printf("----------------------------------------------------------------------------------------\n");

    const NodePenjualan *curr = sys->head_penjualan;
    char rp_h[28], rp_t[28];
    while (curr != NULL) {
        NodeTanaman *t = cariTanaman(sys->head_tanaman, curr->data.id_tanaman);
        const char *nama = (t != NULL) ? t->data.nama : "Tidak diketahui";
        formatRupiah(curr->data.harga_satuan, rp_h, sizeof(rp_h));
        formatRupiah(curr->data.total_penjualan, rp_t, sizeof(rp_t));
        printf("%-4d %-12s %-16s %-16s %-10.2f %-14s %s\n",
               curr->data.id_transaksi, curr->data.tanggal, nama,
               curr->data.nama_pembeli, curr->data.jumlah, rp_h, rp_t);
        curr = curr->next;
    }
}

void menuPenjualan(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== PENJUALAN ===\n");
        printf("1. Catat Transaksi Penjualan\n");
        printf("2. Tampilkan Daftar Penjualan\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        switch (pilih) {
            case 1: catatPenjualan(sys); break;
            case 2: tampilkanPenjualan(sys); break;
            case 0: break;
            default: printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

/* ==================== DISTRIBUSI ==================== */

void catatDistribusi(SistemFarmCare *sys) {
    printf("\n--- Catat Pengiriman / Distribusi ---\n");
    printf("Masukkan ID Transaksi Penjualan jika pengiriman berasal dari penjualan yang sudah dicatat,\n");
    printf("atau masukkan 0 untuk pengiriman langsung.\n");

    int id_trx = bacaInt("ID Transaksi (0 = langsung): ");
    Distribusi d;
    memset(&d, 0, sizeof(Distribusi));
    d.id_distribusi = sys->next_id_distribusi++;
    d.id_transaksi = id_trx;

    NodeTanaman *tanaman = NULL;
    if (id_trx > 0) {
        NodePenjualan *trx = cariPenjualan(sys->head_penjualan, id_trx);
        if (trx == NULL) {
            printf("Transaksi penjualan ID %d tidak ditemukan.\n", id_trx);
            sys->next_id_distribusi--;
            return;
        }
        if (transaksiSudahDidistribusikan(sys->head_distribusi, id_trx)) {
            printf("Transaksi penjualan ID %d sudah memiliki catatan distribusi.\n", id_trx);
            sys->next_id_distribusi--;
            return;
        }
        tanaman = cariTanaman(sys->head_tanaman, trx->data.id_tanaman);
        d.id_tanaman = trx->data.id_tanaman;
        d.jumlah = trx->data.jumlah;
        snprintf(d.penerima, sizeof(d.penerima), "%s", trx->data.nama_pembeli);
        /* Stok tidak dipotong lagi karena sudah dikurangi pada saat penjualan */
        d.sudah_potong_stok = 0;

        printf("Terkait Penjualan #%d: %s sejumlah %.2f kepada %s\n",
               id_trx, (tanaman != NULL) ? tanaman->data.nama : "-", d.jumlah, d.penerima);
    } else {
        d.id_tanaman = bacaInt("ID Tanaman                 : ");
        tanaman = cariTanaman(sys->head_tanaman, d.id_tanaman);
        if (tanaman == NULL) {
            printf("Tanaman dengan ID %d tidak ditemukan.\n", d.id_tanaman);
            sys->next_id_distribusi--;
            return;
        }
        bacaBaris("Nama Pembeli / Penerima    : ", d.penerima, sizeof(d.penerima));
        d.jumlah = bacaDouble("Jumlah dikirim             : ");
        if (d.jumlah <= 0) {
            printf("Jumlah pengiriman harus lebih besar dari 0.\n");
            sys->next_id_distribusi--;
            return;
        }
        if (d.jumlah > tanaman->data.stok) {
            printf("Pengiriman ditolak: stok tidak mencukupi (tersedia %.2f %s).\n",
                   tanaman->data.stok, tanaman->data.satuan);
            sys->next_id_distribusi--;
            return;
        }
        d.sudah_potong_stok = 1;
    }

    bacaBaris("Tujuan Pengiriman          : ", d.tujuan, sizeof(d.tujuan));
    bacaBaris("Tanggal Kirim (DD-MM-YYYY) : ", d.tanggal, sizeof(d.tanggal));
    do {
        d.biaya_distribusi = bacaDouble("Biaya Distribusi (Rp)      : ");
        if (d.biaya_distribusi < 0) {
            printf("Biaya distribusi tidak boleh negatif.\n");
        }
    } while (d.biaya_distribusi < 0);

    printf("Status Pengiriman (1. Diproses, 2. Dikirim, 3. Selesai): ");
    int st = bacaInt("");
    if (st >= 1 && st <= 3) {
        d.status = (StatusDistribusi)st;
    } else {
        d.status = DIST_DIPROSES;
    }

    NodeDistribusi *baru = (NodeDistribusi *)malloc(sizeof(NodeDistribusi));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        sys->next_id_distribusi--;
        return;
    }
    baru->data = d;
    baru->next = NULL;

    if (sys->head_distribusi == NULL) {
        sys->head_distribusi = baru;
    } else {
        NodeDistribusi *curr = sys->head_distribusi;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    if (d.sudah_potong_stok == 1 && tanaman != NULL) {
        tanaman->data.stok -= d.jumlah;
        catatLogStok(sys, d.id_tanaman, d.tanggal, "Distribusi langsung", -d.jumlah, tanaman->data.stok);
    }

    char ket[120];
    snprintf(ket, sizeof(ket), "Distribusi #%d ke %s (%.2f)",
             d.id_distribusi, d.tujuan, d.jumlah);
    pushRiwayat(sys, AKSI_DISTRIBUSI, d.id_distribusi, d.id_tanaman, 0.0,
                d.jumlah, d.sudah_potong_stok, ket);
    sys->ada_perubahan = 1;

    printf("Data distribusi #%d berhasil dicatat dengan status %s.\n",
           d.id_distribusi, namaStatusDistribusi(d.status));
}

void tampilkanDistribusi(const SistemFarmCare *sys) {
    printf("\n=== Daftar Pengiriman / Distribusi ===\n");
    if (sys->head_distribusi == NULL) {
        printf("Belum ada data distribusi.\n");
        return;
    }

    printf("%-4s %-5s %-14s %-15s %-15s %-12s %-9s %-13s %s\n",
           "ID", "Trx", "Komoditas", "Tujuan", "Penerima", "Tanggal", "Jumlah", "Biaya", "Status");
    printf("---------------------------------------------------------------------------------------------------------\n");

    const NodeDistribusi *curr = sys->head_distribusi;
    double total_biaya = 0.0;
    char rp[28];
    while (curr != NULL) {
        NodeTanaman *t = cariTanaman(sys->head_tanaman, curr->data.id_tanaman);
        const char *nama = (t != NULL) ? t->data.nama : "-";
        formatRupiah(curr->data.biaya_distribusi, rp, sizeof(rp));
        printf("%-4d %-5d %-14s %-15s %-15s %-12s %-9.2f %-13s %s\n",
               curr->data.id_distribusi, curr->data.id_transaksi, nama,
               curr->data.tujuan, curr->data.penerima, curr->data.tanggal,
               curr->data.jumlah, rp, namaStatusDistribusi(curr->data.status));
        total_biaya += curr->data.biaya_distribusi;
        curr = curr->next;
    }
    formatRupiah(total_biaya, rp, sizeof(rp));
    printf("Total Biaya Distribusi: %s\n", rp);
}

void ubahStatusDistribusi(SistemFarmCare *sys) {
    printf("\n--- Ubah Status Pengiriman ---\n");
    int id = bacaInt("Masukkan ID Distribusi: ");
    NodeDistribusi *curr = sys->head_distribusi;
    while (curr != NULL && curr->data.id_distribusi != id) {
        curr = curr->next;
    }
    if (curr == NULL) {
        printf("Data distribusi ID %d tidak ditemukan.\n", id);
        return;
    }

    printf("Status saat ini: %s\n", namaStatusDistribusi(curr->data.status));
    printf("Pilih status baru (1. Diproses, 2. Dikirim, 3. Selesai): ");
    int st = bacaInt("");
    if (st >= 1 && st <= 3) {
        curr->data.status = (StatusDistribusi)st;
        sys->ada_perubahan = 1;
        printf("Status distribusi ID %d diubah menjadi %s.\n",
               id, namaStatusDistribusi(curr->data.status));
    } else {
        printf("Status tidak valid.\n");
    }
}

void menuDistribusi(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== DISTRIBUSI ===\n");
        printf("1. Catat Pengiriman\n");
        printf("2. Tampilkan Daftar Distribusi & Total Biaya\n");
        printf("3. Ubah Status Pengiriman\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        switch (pilih) {
            case 1: catatDistribusi(sys); break;
            case 2: tampilkanDistribusi(sys); break;
            case 3: ubahStatusDistribusi(sys); break;
            case 0: break;
            default: printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

/* ==================== STACK RIWAYAT / UNDO (LIFO) ==================== */

void pushRiwayat(SistemFarmCare *sys, JenisAksi aksi, int id_target, int id_tanaman,
                 double nilai_lama, double jumlah_perubahan, int flag_ekstra,
                 const char *deskripsi) {
    NodeRiwayat *baru = (NodeRiwayat *)malloc(sizeof(NodeRiwayat));
    if (baru == NULL) {
        return;
    }
    baru->jenis_aksi = aksi;
    baru->id_target = id_target;
    baru->id_tanaman = id_tanaman;
    baru->nilai_lama = nilai_lama;
    baru->jumlah_perubahan = jumlah_perubahan;
    baru->flag_ekstra = flag_ekstra;
    snprintf(baru->deskripsi, sizeof(baru->deskripsi), "%s", deskripsi);

    /* Prinsip LIFO: node baru selalu menjadi puncak stack */
    baru->next = sys->top_riwayat;
    sys->top_riwayat = baru;
}

void undoTindakanTerakhir(SistemFarmCare *sys) {
    if (sys->top_riwayat == NULL) {
        printf("Stack riwayat kosong. Tidak ada tindakan yang dapat dibatalkan.\n");
        return;
    }

    NodeRiwayat *top = sys->top_riwayat;
    sys->top_riwayat = top->next;

    NodeTanaman *tanaman = cariTanaman(sys->head_tanaman, top->id_tanaman);

    switch (top->jenis_aksi) {
        case AKSI_TAMBAH_PANEN:
            if (tanaman != NULL) {
                tanaman->data.stok -= top->jumlah_perubahan;
                if (tanaman->data.stok < 0) tanaman->data.stok = 0;
                catatLogStok(sys, top->id_tanaman, "UNDO", "Batal panen",
                             -top->jumlah_perubahan, tanaman->data.stok);
            }
            hapusNodePanenById(sys, top->id_target);
            break;

        case AKSI_UBAH_HARGA:
            if (tanaman != NULL) {
                tanaman->data.harga_jual = top->nilai_lama;
            }
            break;

        case AKSI_PENJUALAN:
            if (tanaman != NULL) {
                tanaman->data.stok += top->jumlah_perubahan;
                catatLogStok(sys, top->id_tanaman, "UNDO", "Batal penjualan",
                             top->jumlah_perubahan, tanaman->data.stok);
            }
            hapusNodePenjualanById(sys, top->id_target);
            break;

        case AKSI_DISTRIBUSI:
            if (top->flag_ekstra == 1 && tanaman != NULL) {
                tanaman->data.stok += top->jumlah_perubahan;
                catatLogStok(sys, top->id_tanaman, "UNDO", "Batal distribusi",
                             top->jumlah_perubahan, tanaman->data.stok);
            }
            hapusNodeDistribusiById(sys, top->id_target);
            break;
    }

    sys->ada_perubahan = 1;
    printf("Undo berhasil: [%s] telah dibatalkan.\n", top->deskripsi);
    free(top);
}

void menuRiwayatUndo(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== RIWAYAT / UNDO (STACK LIFO) ===\n");
        printf("1. Lihat Riwayat Tindakan\n");
        printf("2. Batalkan Tindakan Terakhir (Undo)\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        if (pilih == 1) {
            if (sys->top_riwayat == NULL) {
                printf("Belum ada riwayat tindakan pada sesi ini.\n");
            } else {
                const NodeRiwayat *curr = sys->top_riwayat;
                int no = 1;
                printf("Urutan dari yang paling baru (Top Stack):\n");
                while (curr != NULL) {
                    printf("%d. %s\n", no++, curr->deskripsi);
                    curr = curr->next;
                }
            }
        } else if (pilih == 2) {
            undoTindakanTerakhir(sys);
        } else if (pilih != 0) {
            printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}
