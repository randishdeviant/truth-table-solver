# Truth Table Solver C++17

Program penyelesai tabel kebenaran (*truth table solver*) logika proposisional berbasis C++17. Program ini dirancang dalam satu file tunggal (*single-file*) tanpa menggunakan library eksternal, pointer mentah (*raw pointers*), ataupun manajemen memori dinamik yang kompleks.

---

## Fitur & Operasi yang Didukung

- **Variabel**: Satu huruf kapital `A` sampai `Z`.
- **Nilai Kebenaran**: Menggunakan format `T` (True) dan `F` (False).
- **Operator Logika** (diurutkan dari prioritas terkuat ke terlemah):
  1. `NOT` (Unary, kanan-asosiatif)
  2. `AND` (Konjungsi, kiri-asosiatif)
  3. `OR` (Disjungsi, kiri-asosiatif)
  4. `IMP` (Implikasi $\to$, kanan-asosiatif)
  5. `IFF` (Biimplikasi $\leftrightarrow$, kiri-asosiatif)
- **Tanda Kurung**: `(` dan `)` untuk mengelompokkan sub-ekspresi.

---

## Cara Pakai

### 1. Kompilasi
Gunakan compiler C++17 dengan flag peringatan penuh:
```bash
g++ -std=c++17 -Wall -Wextra -pedantic tabel_kebenaran.cpp -o tabel_kebenaran
```

### 2. Menjalankan Program
Jalankan binary hasil kompilasi:
```bash
./tabel_kebenaran
```

### 3. Format Input
* **PENTING**: Setiap token **wajib dipisahkan oleh spasi**, termasuk tanda kurung dan operator.
* Contoh Input:
  ```text
  ( A AND B ) IMP NOT C
  ```

---

## Cara Kerja (Arsitektur Pipeline 7 Tahap)

Program diorkestrasi melalui 7 tahap berurutan secara ketat:
1. **Input Reader (`bacaInput`)**: Membaca satu baris ekspresi logika dari standar input (`std::cin`).
2. **Lexer (`lexer`)**: Memecah string input berdasarkan spasi menjadi token-token terstruktur (`JenisToken`), serta mendeteksi token ilegal.
3. **Parser (`parser`)**: Menggunakan metode *Recursive Descent* sesuai grammar acuan untuk membangun *Abstract Syntax Tree* (AST) yang disimpan di dalam `std::vector<Node>` berbasis indeks integer.
4. **Pengumpul Variabel (`kumpulkanVariabel`)**: Melakukan traversal DFS (kiri ke kanan) pada AST untuk mengumpulkan variabel unik dan memvalidasi batas maksimum variabel.
5. **Generator Kombinasi (`generateKombinasi`)**: Menghasilkan seluruh kombinasi nilai kebenaran ($2^N$ baris) dengan variabel pertama sebagai bit paling signifikan (MSB).
6. **Evaluator (`evaluator`)**: Mengevaluasi nilai node AST secara rekursif berdasarkan penugasan nilai variabel pada baris tersebut.
7. **Printer (`cetakTabel`)**: Mengumpulkan seluruh sub-operasi logika (sub-ekspresi), mengurutkannya dari prioritas operator terkuat ke terlemah (`NOT` $\to$ `AND` $\to$ `OR` $\to$ `IMP` $\to$ `IFF`), lalu mencetak tabel lengkap dengan perataan kolom yang rapi.

---

## Limitasi

1. **Batasan Variabel**: Maksimal **3 variabel unik** per ekspresi. Jika melebihi 3 variabel, program akan menghentikan eksekusi dan memunculkan pesan error.
2. **Sintaks Spasi**: Token yang tidak dipisahkan oleh spasi (misal: `AANDB` atau `(A)`) akan dianggap sebagai token tidak dikenal oleh lexer.
3. **Penanganan Error**: Program berhenti pada error pertama yang ditemukan (meliputi kesalahan input kosong, token tak dikenal, kurung tidak seimbang, operator di posisi salah, atau token berlebih).