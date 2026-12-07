# Flappy Bird Terminal

Game Flappy Bird yang dimainkan langsung di terminal, dibuat dengan bahasa C++.

## Cara Memainkan Game

### 1. Yang Dibutuhkan
- Compiler `g++` (mendukung C++17).
- Terminal Linux (misalnya CoCalc) atau Windows.
- Opsional: speaker dan pemutar suara agar suara terdengar. Di Linux, game mencoba `paplay`, `aplay`, `afplay`, atau `ffplay`. Jika tidak ada, game tetap bisa dimainkan tanpa suara.

### 2. Cara Menjalankan

**Linux / CoCalc**
```bash
g++ -std=c++17 -O0 -Wall -Wextra flappy_trem.cpp -o flappy_trem
./flappy_trem
```

**Windows**
```bash
g++ -std=c++17 -O0 -static flappy_trem.cpp -o flappy_trem.exe -lwinmm
flappy_trem.exe
```

> Catatan: komentar di awal kode menulis nama file `flappy_term.cpp`. Pakai nama file yang sesuai dengan file kalian (`flappy_trem.cpp`).

### 3. Langkah Bermain
1. Ketik nama pemain lalu tekan Enter (tidak boleh kosong).
2. Tunggu animasi loading selesai.
3. Pada layar **START GAME**, tekan **Spasi** atau **Panah Atas** untuk memulai.
4. Tunggu hitung mundur 3 detik.
5. Terbangkan burung melewati celah pipa sampai kalah.
6. Pada layar **GAME OVER**, tekan **R** untuk main lagi atau **Q** untuk ke menu.

### 4. Kontrol

| Tombol | Fungsi |
|---|---|
| Spasi / Panah Atas / W | Burung melompat (di menu: pilihan naik) |
| Panah Bawah / S | Burung turun cepat (di menu: pilihan turun) |
| R | Main lagi (saat Game Over) |
| Q | Kembali ke menu |
| Enter | Memilih menu |

### 5. Aturan Permainan
- Burung (`O`) bergerak naik-turun, pipa (`#`) bergerak dari kanan ke kiri.
- Setiap pipa yang berhasil dilewati menambah **1 skor**.
- Game berakhir jika burung **menabrak pipa** atau **keluar dari layar** (atas atau bawah). Burung berubah menjadi `X`.
- Jika skor melebihi high score sebelumnya, muncul tulisan **REKOR BARU**.
- Skor yang masuk 5 besar disimpan di file `skor.txt`.

**Julukan berdasarkan skor**

| Skor | Julukan |
|---|---|
| 0 | Belum Terbang |
| 1 - 4 | Burung Pemula |
| 5 - 9 | Pilot Handal |
| 10 - 19 | Master Terbang |
| 20 ke atas | Legenda Langit |

### 6. Menu Setelah Bermain
Gunakan Panah Atas/Bawah lalu Enter:
- Main lagi
- Papan skor Top 5
- Cari pemain
- Statistik skor
- Riwayat sesi ini
- Tes suara
- Keluar

## Pembagian Tugas Kelompok

| Anggota | Nama | Tugas |
|---|---|---|
| Anggota 1 | MAYLA AGUSTINA | #include, #ifdef Windows/Linux, #define, konstanta const, variabel global, jeda, pembuatan suara WAV (simpanWav, buatKicau, buatNada), mainkanSuara, tesSuara |
| Anggota 2 | EXEL PANJI IRAWAN | Pengaturan terminal, prosesHuruf dan bacaTombol, urutkanSkor, cariNama, simpanSkor/muatSkor/tambahSkor, julukan, rataRata, simpanganBaku |
| Anggota 3 | MUHAMAD ANDHIKA PRASETIA | acakCelah, barisBurung, resetGame, updateBurung, kenaPipa, langkahMain, perbaruiLayar, tulisTengah, kodeWarna |
| Anggota 4 | GIBRAL PUTRA | Gambar layar, animasiLoading, menuInteraktif, tungguEnter, semua fungsi tampi, menuAkhir, jalankanGame, main |
