#include "farmcare.h"

static void bersihkanSeparator(char *s) {
    for (int i = 0; s[i] != '\0'; i++) {
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') {
            s[i] = ' ';
        }
    }
}

static int ambilKolom(char **cursor, char *out, int max_len) {
    if (*cursor == NULL) {
        out[0] = '\0';
        return 0;
    }
    char *sep = strchr(*cursor, '|');
    if (sep != NULL) {
        size_t len = (size_t)(sep - *cursor);
        if ((int)len >= max_len) len = (size_t)(max_len - 1);
        strncpy(out, *cursor, len);
        out[len] = '\0';
        *cursor = sep + 1;
    } else {
        size_t len = strlen(*cursor);
        while (len > 0 && ((*cursor)[len - 1] == '\n' || (*cursor)[len - 1] == '\r')) {
            len--;
        }
        if ((int)len >= max_len) len = (size_t)(max_len - 1);
        strncpy(out, *cursor, len);
        out[len] = '\0';
        *cursor = NULL;
    }
    return 1;
}

void tampilkanMenu(void) {
    printf("\n========== FARMCARE ==========\n");
    printf("1.  Dashboard\n");
    printf("2.  Kelola Data Tanaman\n");
    printf("3.  Pencatatan Hasil Panen\n");
    printf("4.  Pengelolaan Persediaan\n");
    printf("5.  Biaya Produksi\n");
    printf("6.  Harga Jual\n");
    printf("7.  Penjualan\n");
    printf("8.  Distribusi\n");
    printf("9.  Laporan dan Keuntungan\n");
    printf("10. Riwayat / Undo\n");
    printf("11. Simpan Data\n");
    printf("12. Keluar\n");
    printf("==============================\n");
}

void hitungKeuntunganKomoditas(const SistemFarmCare *sys, int id_tanaman,
                               double *pendapatan, double *biaya_alokasi,
                               double *biaya_dist, double *keuntungan) {
    double tot_panen = 0.0;
    double tot_terjual = 0.0;
    double tot_pendapatan = 0.0;
    double tot_biaya_prod = 0.0;
    double tot_biaya_dist = 0.0;

    const NodePanen *p = sys->head_panen;
    while (p != NULL) {
        if (p->data.id_tanaman == id_tanaman) {
            tot_panen += p->data.jumlah_panen;
        }
        p = p->next;
    }

    const NodePenjualan *j = sys->head_penjualan;
    while (j != NULL) {
        if (j->data.id_tanaman == id_tanaman) {
            tot_terjual += j->data.jumlah;
            tot_pendapatan += j->data.total_penjualan;
        }
        j = j->next;
    }

    const NodeBiaya *b = sys->head_biaya;
    while (b != NULL) {
        if (b->data.id_tanaman == id_tanaman) {
            tot_biaya_prod += b->data.total_biaya;
        }
        b = b->next;
    }

    const NodeDistribusi *d = sys->head_distribusi;
    while (d != NULL) {
        if (d->data.id_tanaman == id_tanaman) {
            tot_biaya_dist += d->data.biaya_distribusi;
        }
        d = d->next;
    }

    /* Alokasi biaya produksi secara proporsional terhadap jumlah produk yang terjual */
    double alokasi = 0.0;
    if (tot_panen > 0.0) {
        double rasio = tot_terjual / tot_panen;
        if (rasio > 1.0) rasio = 1.0;
        alokasi = rasio * tot_biaya_prod;
    } else if (tot_terjual > 0.0) {
        alokasi = tot_biaya_prod;
    }

    *pendapatan = tot_pendapatan;
    *biaya_alokasi = alokasi;
    *biaya_dist = tot_biaya_dist;
    *keuntungan = tot_pendapatan - alokasi - tot_biaya_dist;
}

void tampilkanDashboard(const SistemFarmCare *sys) {
    int jml_komoditas = 0;
    double tot_panen = 0.0;
    double tot_stok = 0.0;
    double tot_penjualan = 0.0;
    double tot_keuntungan = 0.0;

    const NodeTanaman *t = sys->head_tanaman;
    while (t != NULL) {
        double p = 0, ba = 0, bd = 0, k = 0;
        jml_komoditas++;
        tot_stok += t->data.stok;
        hitungKeuntunganKomoditas(sys, t->data.id, &p, &ba, &bd, &k);
        tot_penjualan += p;
        tot_keuntungan += k;
        t = t->next;
    }

    const NodePanen *pan = sys->head_panen;
    while (pan != NULL) {
        tot_panen += pan->data.jumlah_panen;
        pan = pan->next;
    }

    char rp_jual[32], rp_untung[32];
    formatRupiah(tot_penjualan, rp_jual, sizeof(rp_jual));
    formatRupiah(tot_keuntungan, rp_untung, sizeof(rp_untung));

    printf("\n============== DASHBOARD FARMCARE ==============\n");
    printf("Jumlah Komoditas     : %d jenis\n", jml_komoditas);
    printf("Total Hasil Panen    : %.2f (akumulasi seluruh satuan)\n", tot_panen);
    printf("Total Stok Tersedia  : %.2f (akumulasi seluruh satuan)\n", tot_stok);
    printf("Total Nilai Penjualan: %s\n", rp_jual);
    printf("Estimasi Keuntungan  : %s\n", rp_untung);
    printf("================================================\n");
}

static void tampilkanLaporanKeuntungan(const SistemFarmCare *sys) {
    printf("\n=== Laporan Estimasi Keuntungan Per Komoditas ===\n");
    if (sys->head_tanaman == NULL) {
        printf("Belum ada data komoditas.\n");
        return;
    }

    printf("%-16s %-14s %-14s %-14s %-14s %-8s %s\n",
           "Komoditas", "Pendapatan", "Alok.Biaya", "Biaya Dist.", "Keuntungan", "Margin", "Status");
    printf("-----------------------------------------------------------------------------------------------\n");

    double sum_pend = 0, sum_ba = 0, sum_bd = 0, sum_untung = 0;
    const NodeTanaman *t = sys->head_tanaman;
    char s_p[24], s_ba[24], s_bd[24], s_k[24];

    while (t != NULL) {
        double p = 0, ba = 0, bd = 0, k = 0;
        hitungKeuntunganKomoditas(sys, t->data.id, &p, &ba, &bd, &k);

        double persen = (p > 0.0) ? (k / p) * 100.0 : 0.0;
        const char *status;
        if (k > 0.0) status = "Untung";
        else if (k < 0.0) status = "Rugi";
        else status = "Impas";

        formatRupiah(p, s_p, sizeof(s_p));
        formatRupiah(ba, s_ba, sizeof(s_ba));
        formatRupiah(bd, s_bd, sizeof(s_bd));
        formatRupiah(k, s_k, sizeof(s_k));

        printf("%-16s %-14s %-14s %-14s %-14s %6.1f%%  %s\n",
               t->data.nama, s_p, s_ba, s_bd, s_k, persen, status);

        sum_pend += p;
        sum_ba += ba;
        sum_bd += bd;
        sum_untung += k;
        t = t->next;
    }

    formatRupiah(sum_pend, s_p, sizeof(s_p));
    formatRupiah(sum_ba, s_ba, sizeof(s_ba));
    formatRupiah(sum_bd, s_bd, sizeof(s_bd));
    formatRupiah(sum_untung, s_k, sizeof(s_k));
    printf("-----------------------------------------------------------------------------------------------\n");
    printf("%-16s %-14s %-14s %-14s %-14s\n",
           "TOTAL", s_p, s_ba, s_bd, s_k);
}

void tampilkanLaporan(const SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== LAPORAN DAN KEUNTUNGAN ===\n");
        printf("1. Laporan Data Panen\n");
        printf("2. Laporan Stok Tersedia\n");
        printf("3. Laporan Transaksi Penjualan\n");
        printf("4. Laporan Distribusi\n");
        printf("5. Laporan Estimasi Keuntungan\n");
        printf("6. Tampilkan Semua Laporan\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih laporan: ");

        switch (pilih) {
            case 1: tampilkanRiwayatPanen(sys); break;
            case 2: tampilkanDaftarTanaman(sys); break;
            case 3: tampilkanPenjualan(sys); break;
            case 4: tampilkanDistribusi(sys); break;
            case 5: tampilkanLaporanKeuntungan(sys); break;
            case 6:
                tampilkanDaftarTanaman(sys);
                tampilkanRiwayatPanen(sys);
                tampilkanPenjualan(sys);
                tampilkanDistribusi(sys);
                tampilkanLaporanKeuntungan(sys);
                break;
            case 0: break;
            default: printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

/* ==================== FILE PROCESSING ==================== */

static void buatPath(char *out, int ukuran, const char *folder, const char *nama_file) {
    if (folder != NULL && strlen(folder) > 0) {
        snprintf(out, ukuran, "%s/%s", folder, nama_file);
    } else {
        snprintf(out, ukuran, "%s", nama_file);
    }
}

int simpanData(SistemFarmCare *sys, const char *folder) {
    char path[256];
    int sukses = 1;

    /* 1. Simpan data tanaman */
    buatPath(path, sizeof(path), folder, "data_tanaman.txt");
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Gagal membuka file %s untuk menulis.\n", path);
        return 0;
    }
    const NodeTanaman *t = sys->head_tanaman;
    while (t != NULL) {
        Tanaman tmp = t->data;
        bersihkanSeparator(tmp.nama);
        bersihkanSeparator(tmp.kategori);
        bersihkanSeparator(tmp.satuan);
        bersihkanSeparator(tmp.catatan);
        fprintf(fp, "%d|%s|%s|%s|%.2f|%.2f|%s\n",
                tmp.id, tmp.nama, tmp.kategori, tmp.satuan,
                tmp.harga_jual, tmp.stok, tmp.catatan);
        t = t->next;
    }
    fclose(fp);

    /* 2. Simpan data panen */
    buatPath(path, sizeof(path), folder, "data_panen.txt");
    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Gagal membuka file %s untuk menulis.\n", path);
        return 0;
    }
    const NodePanen *p = sys->head_panen;
    while (p != NULL) {
        DataPanen tmp = p->data;
        bersihkanSeparator(tmp.tanggal);
        bersihkanSeparator(tmp.kualitas);
        bersihkanSeparator(tmp.lokasi);
        fprintf(fp, "%d|%d|%s|%.2f|%s|%s\n",
                tmp.id_panen, tmp.id_tanaman, tmp.tanggal,
                tmp.jumlah_panen, tmp.kualitas, tmp.lokasi);
        p = p->next;
    }
    fclose(fp);

    /* 3. Simpan data biaya produksi */
    buatPath(path, sizeof(path), folder, "data_biaya.txt");
    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Gagal membuka file %s untuk menulis.\n", path);
        return 0;
    }
    const NodeBiaya *b = sys->head_biaya;
    while (b != NULL) {
        BiayaProduksi tmp = b->data;
        bersihkanSeparator(tmp.tanggal);
        bersihkanSeparator(tmp.keterangan);

        double val_union = 0.0;
        switch (tmp.jenis) {
            case BIAYA_BIBIT:
            case BIAYA_PUPUK:
            case BIAYA_PESTISIDA:
                val_union = tmp.detail.jumlah_barang;
                break;
            case BIAYA_TENAGA_KERJA:
                val_union = (double)tmp.detail.jumlah_hari_kerja;
                break;
            case BIAYA_SEWA_ALAT:
            case BIAYA_LAINNYA:
                val_union = tmp.detail.biaya_rupiah;
                break;
        }

        fprintf(fp, "%d|%d|%s|%d|%.2f|%.2f|%.2f|%s\n",
                tmp.id_biaya, tmp.id_tanaman, tmp.tanggal,
                (int)tmp.jenis, val_union, tmp.tarif_satuan,
                tmp.total_biaya, tmp.keterangan);
        b = b->next;
    }
    fclose(fp);

    /* 4. Simpan data penjualan */
    buatPath(path, sizeof(path), folder, "data_penjualan.txt");
    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Gagal membuka file %s untuk menulis.\n", path);
        return 0;
    }
    const NodePenjualan *j = sys->head_penjualan;
    while (j != NULL) {
        TransaksiPenjualan tmp = j->data;
        bersihkanSeparator(tmp.nama_pembeli);
        bersihkanSeparator(tmp.tanggal);
        fprintf(fp, "%d|%d|%s|%s|%.2f|%.2f|%.2f\n",
                tmp.id_transaksi, tmp.id_tanaman, tmp.nama_pembeli,
                tmp.tanggal, tmp.jumlah, tmp.harga_satuan, tmp.total_penjualan);
        j = j->next;
    }
    fclose(fp);

    /* 5. Simpan data distribusi */
    buatPath(path, sizeof(path), folder, "data_distribusi.txt");
    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Gagal membuka file %s untuk menulis.\n", path);
        return 0;
    }
    const NodeDistribusi *d = sys->head_distribusi;
    while (d != NULL) {
        Distribusi tmp = d->data;
        bersihkanSeparator(tmp.tujuan);
        bersihkanSeparator(tmp.penerima);
        bersihkanSeparator(tmp.tanggal);
        fprintf(fp, "%d|%d|%d|%s|%s|%s|%.2f|%.2f|%d|%d\n",
                tmp.id_distribusi, tmp.id_transaksi, tmp.id_tanaman,
                tmp.tujuan, tmp.penerima, tmp.tanggal,
                tmp.jumlah, tmp.biaya_distribusi, (int)tmp.status,
                tmp.sudah_potong_stok);
        d = d->next;
    }
    fclose(fp);

    if (sukses) {
        sys->ada_perubahan = 0;
        printf("Seluruh data berhasil disimpan ke folder '%s'.\n", folder);
    }
    return sukses;
}

void muatData(SistemFarmCare *sys, const char *folder) {
    char path[256];
    char line[512];
    char col[128];

    /* 1. Muat tanaman */
    buatPath(path, sizeof(path), folder, "data_tanaman.txt");
    FILE *fp = fopen(path, "r");
    if (fp != NULL) {
        NodeTanaman *tail = NULL;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strlen(line) <= 1) continue;
            Tanaman t;
            memset(&t, 0, sizeof(Tanaman));
            char *cur = line;
            if (!ambilKolom(&cur, col, sizeof(col))) continue;
            t.id = atoi(col);
            ambilKolom(&cur, t.nama, sizeof(t.nama));
            ambilKolom(&cur, t.kategori, sizeof(t.kategori));
            ambilKolom(&cur, t.satuan, sizeof(t.satuan));
            ambilKolom(&cur, col, sizeof(col)); t.harga_jual = atof(col);
            ambilKolom(&cur, col, sizeof(col)); t.stok = atof(col);
            ambilKolom(&cur, t.catatan, sizeof(t.catatan));

            NodeTanaman *node = (NodeTanaman *)malloc(sizeof(NodeTanaman));
            if (node != NULL) {
                node->data = t;
                node->next = NULL;
                if (sys->head_tanaman == NULL) sys->head_tanaman = node;
                else tail->next = node;
                tail = node;
                if (t.id >= sys->next_id_tanaman) sys->next_id_tanaman = t.id + 1;
            }
        }
        fclose(fp);
    }

    /* 2. Muat panen */
    buatPath(path, sizeof(path), folder, "data_panen.txt");
    fp = fopen(path, "r");
    if (fp != NULL) {
        NodePanen *tail = NULL;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strlen(line) <= 1) continue;
            DataPanen p;
            memset(&p, 0, sizeof(DataPanen));
            char *cur = line;
            if (!ambilKolom(&cur, col, sizeof(col))) continue;
            p.id_panen = atoi(col);
            ambilKolom(&cur, col, sizeof(col)); p.id_tanaman = atoi(col);
            ambilKolom(&cur, p.tanggal, sizeof(p.tanggal));
            ambilKolom(&cur, col, sizeof(col)); p.jumlah_panen = atof(col);
            ambilKolom(&cur, p.kualitas, sizeof(p.kualitas));
            ambilKolom(&cur, p.lokasi, sizeof(p.lokasi));

            NodePanen *node = (NodePanen *)malloc(sizeof(NodePanen));
            if (node != NULL) {
                node->data = p;
                node->next = NULL;
                if (sys->head_panen == NULL) sys->head_panen = node;
                else tail->next = node;
                tail = node;
                if (p.id_panen >= sys->next_id_panen) sys->next_id_panen = p.id_panen + 1;
            }
        }
        fclose(fp);
    }

    /* 3. Muat biaya produksi */
    buatPath(path, sizeof(path), folder, "data_biaya.txt");
    fp = fopen(path, "r");
    if (fp != NULL) {
        NodeBiaya *tail = NULL;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strlen(line) <= 1) continue;
            BiayaProduksi b;
            memset(&b, 0, sizeof(BiayaProduksi));
            char *cur = line;
            if (!ambilKolom(&cur, col, sizeof(col))) continue;
            b.id_biaya = atoi(col);
            ambilKolom(&cur, col, sizeof(col)); b.id_tanaman = atoi(col);
            ambilKolom(&cur, b.tanggal, sizeof(b.tanggal));
            ambilKolom(&cur, col, sizeof(col)); b.jenis = (JenisBiaya)atoi(col);
            ambilKolom(&cur, col, sizeof(col)); double val_union = atof(col);
            ambilKolom(&cur, col, sizeof(col)); b.tarif_satuan = atof(col);
            ambilKolom(&cur, col, sizeof(col)); b.total_biaya = atof(col);
            ambilKolom(&cur, b.keterangan, sizeof(b.keterangan));

            switch (b.jenis) {
                case BIAYA_BIBIT:
                case BIAYA_PUPUK:
                case BIAYA_PESTISIDA:
                    b.detail.jumlah_barang = val_union;
                    break;
                case BIAYA_TENAGA_KERJA:
                    b.detail.jumlah_hari_kerja = (int)(val_union + 0.5);
                    break;
                case BIAYA_SEWA_ALAT:
                case BIAYA_LAINNYA:
                    b.detail.biaya_rupiah = val_union;
                    break;
            }

            NodeBiaya *node = (NodeBiaya *)malloc(sizeof(NodeBiaya));
            if (node != NULL) {
                node->data = b;
                node->next = NULL;
                if (sys->head_biaya == NULL) sys->head_biaya = node;
                else tail->next = node;
                tail = node;
                if (b.id_biaya >= sys->next_id_biaya) sys->next_id_biaya = b.id_biaya + 1;
            }
        }
        fclose(fp);
    }

    /* 4. Muat penjualan */
    buatPath(path, sizeof(path), folder, "data_penjualan.txt");
    fp = fopen(path, "r");
    if (fp != NULL) {
        NodePenjualan *tail = NULL;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strlen(line) <= 1) continue;
            TransaksiPenjualan j;
            memset(&j, 0, sizeof(TransaksiPenjualan));
            char *cur = line;
            if (!ambilKolom(&cur, col, sizeof(col))) continue;
            j.id_transaksi = atoi(col);
            ambilKolom(&cur, col, sizeof(col)); j.id_tanaman = atoi(col);
            ambilKolom(&cur, j.nama_pembeli, sizeof(j.nama_pembeli));
            ambilKolom(&cur, j.tanggal, sizeof(j.tanggal));
            ambilKolom(&cur, col, sizeof(col)); j.jumlah = atof(col);
            ambilKolom(&cur, col, sizeof(col)); j.harga_satuan = atof(col);
            ambilKolom(&cur, col, sizeof(col)); j.total_penjualan = atof(col);

            NodePenjualan *node = (NodePenjualan *)malloc(sizeof(NodePenjualan));
            if (node != NULL) {
                node->data = j;
                node->next = NULL;
                if (sys->head_penjualan == NULL) sys->head_penjualan = node;
                else tail->next = node;
                tail = node;
                if (j.id_transaksi >= sys->next_id_transaksi) sys->next_id_transaksi = j.id_transaksi + 1;
            }
        }
        fclose(fp);
    }

    /* 5. Muat distribusi */
    buatPath(path, sizeof(path), folder, "data_distribusi.txt");
    fp = fopen(path, "r");
    if (fp != NULL) {
        NodeDistribusi *tail = NULL;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strlen(line) <= 1) continue;
            Distribusi d;
            memset(&d, 0, sizeof(Distribusi));
            char *cur = line;
            if (!ambilKolom(&cur, col, sizeof(col))) continue;
            d.id_distribusi = atoi(col);
            ambilKolom(&cur, col, sizeof(col)); d.id_transaksi = atoi(col);
            ambilKolom(&cur, col, sizeof(col)); d.id_tanaman = atoi(col);
            ambilKolom(&cur, d.tujuan, sizeof(d.tujuan));
            ambilKolom(&cur, d.penerima, sizeof(d.penerima));
            ambilKolom(&cur, d.tanggal, sizeof(d.tanggal));
            ambilKolom(&cur, col, sizeof(col)); d.jumlah = atof(col);
            ambilKolom(&cur, col, sizeof(col)); d.biaya_distribusi = atof(col);
            ambilKolom(&cur, col, sizeof(col)); d.status = (StatusDistribusi)atoi(col);
            ambilKolom(&cur, col, sizeof(col)); d.sudah_potong_stok = atoi(col);

            NodeDistribusi *node = (NodeDistribusi *)malloc(sizeof(NodeDistribusi));
            if (node != NULL) {
                node->data = d;
                node->next = NULL;
                if (sys->head_distribusi == NULL) sys->head_distribusi = node;
                else tail->next = node;
                tail = node;
                if (d.id_distribusi >= sys->next_id_distribusi) sys->next_id_distribusi = d.id_distribusi + 1;
            }
        }
        fclose(fp);
    }
}

void bebaskanMemori(SistemFarmCare *sys) {
    while (sys->head_tanaman != NULL) {
        NodeTanaman *tmp = sys->head_tanaman;
        sys->head_tanaman = tmp->next;
        free(tmp);
    }
    while (sys->head_panen != NULL) {
        NodePanen *tmp = sys->head_panen;
        sys->head_panen = tmp->next;
        free(tmp);
    }
    while (sys->head_biaya != NULL) {
        NodeBiaya *tmp = sys->head_biaya;
        sys->head_biaya = tmp->next;
        free(tmp);
    }
    while (sys->head_penjualan != NULL) {
        NodePenjualan *tmp = sys->head_penjualan;
        sys->head_penjualan = tmp->next;
        free(tmp);
    }
    while (sys->head_distribusi != NULL) {
        NodeDistribusi *tmp = sys->head_distribusi;
        sys->head_distribusi = tmp->next;
        free(tmp);
    }
    while (sys->head_log_stok != NULL) {
        NodeLogStok *tmp = sys->head_log_stok;
        sys->head_log_stok = tmp->next;
        free(tmp);
    }
    while (sys->top_riwayat != NULL) {
        NodeRiwayat *tmp = sys->top_riwayat;
        sys->top_riwayat = tmp->next;
        free(tmp);
    }
}
