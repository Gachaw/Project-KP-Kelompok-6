#include "farmcare.h"

static void inisialisasiSistem(SistemFarmCare *sys) {
    memset(sys, 0, sizeof(SistemFarmCare));
    sys->next_id_tanaman = 101;
    sys->next_id_panen = 1;
    sys->next_id_biaya = 1;
    sys->next_id_transaksi = 1;
    sys->next_id_distribusi = 1;
    sys->ada_perubahan = 0;
}

int main(int argc, char *argv[]) {
    SistemFarmCare sys;
    const char *folder_data = (argc > 1) ? argv[1] : ".";

    inisialisasiSistem(&sys);
    muatData(&sys, folder_data);

    int pilihan;
    int keluar = 0;

    do {
        tampilkanMenu();
        pilihan = bacaInt("Pilih menu: ");

        switch (pilihan) {
            case 1:
                tampilkanDashboard(&sys);
                break;
            case 2:
                menuKelolaTanaman(&sys);
                break;
            case 3:
                menuPanen(&sys);
                break;
            case 4:
                menuPersediaan(&sys);
                break;
            case 5:
                menuBiayaProduksi(&sys);
                break;
            case 6:
                menuHargaJual(&sys);
                break;
            case 7:
                menuPenjualan(&sys);
                break;
            case 8:
                menuDistribusi(&sys);
                break;
            case 9:
                tampilkanLaporan(&sys);
                break;
            case 10:
                menuRiwayatUndo(&sys);
                break;
            case 11:
                simpanData(&sys, folder_data);
                break;
            case 12: {
                if (sys.ada_perubahan) {
                    char jawab[10];
                    bacaBaris("Ada perubahan yang belum disimpan. Simpan sebelum keluar? (y/n): ",
                        jawab, sizeof(jawab));
                    if (jawab[0] == 'y' || jawab[0] == 'Y') {
                        simpanData(&sys, folder_data);
                    }
                }
                char konf[10];
                bacaBaris("Yakin ingin keluar dari FarmCare? (y/n): ", konf, sizeof(konf));
                if (konf[0] == 'y' || konf[0] == 'Y') {
                    keluar = 1;
                }
                break;
            }
            default:
                printf("Menu tidak tersedia. Pilih angka 1 sampai 12.\n");
        }
    } while (!keluar);

    bebaskanMemori(&sys);
    printf("Terima kasih telah menggunakan FarmCare.\n");
    return 0;
}
