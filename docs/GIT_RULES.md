# Standar Aturan Git, Commit, Release & Push (Universal)

Dokumen ini adalah standar kerja Git yang bersifat universal dan dapat disalin ke repositori proyek mana pun. Seluruh aturan di dalamnya dirancang untuk menjaga riwayat repositori tetap bersih, auditabel, aman dari file nyasar, serta kompatibel penuh dengan alur kerja AI agent yang bersifat *read-only*.

---

## 1. Aturan Utama Eksekusi & Peran AI Agent

* **Eksekusi manual oleh pemilik repo:** AI agent **dilarang keras** menjalankan perintah Git yang mengubah state repositori (`git checkout`, `git switch`, `git add`, `git rm`, `git mv`, `git commit`, `git tag`, `git merge`, `git rebase`, `git cherry-pick`, `git reset`, `git clean`, `git push`, atau menghapus file).
* **Peran AI agent terbatas pada *read-only*:** agent hanya boleh memeriksa kondisi repo (`git status`, `git branch`, `git tag -l`, `git log`, `git diff`, membaca hook dan file workflow CI), lalu menyajikan rangkaian perintah lengkap siap salin di chat agar pemilik repo yang mengeksekusinya.
* **Lingkungan shell:** seluruh perintah yang dihasilkan wajib kompatibel dengan **Bash (Linux / WSL2 / macOS)** dan tidak mencampur sintaks PowerShell atau CMD.

---

## 2. Aturan Staging & Kebersihan Working Tree

* **Staging eksplisit (wajib):** dilarang memakai `git add -A`, `git add .`, atau `git add -u` secara membabi buta. Setiap `git add <path...>` wajib menyebut path file nyata hasil audit `git status --short -uall`.
* **Anti file nyasar:** sebelum staging, periksa apakah ada file sementara, artefak build, binary lokal, log debug, script uji coba scratch, atau file `.env` yang tidak boleh masuk ke Git.
* **Cek hook lokal:** periksa `.git/hooks/pre-commit` jika ada. Jika hook menjalankan build/lint otomatis, pastikan urutan branch dan file yang di-stage tetap lolos hook tersebut. Penggunaaan `--no-verify` hanya diizinkan secara sadar pada kondisi terarah (dan wajib dijelaskan alasannya).
* **Jaga rahasia (secrets):** jangan pernah men-stage API key, PAT, private key SSH, sertifikat, atau file konfigurasi lokal berisi kredensial.

---

## 3. Strategi Branching (GitFlow)

| Branch | Peran | Aturan Merge |
| :--- | :--- | :--- |
| `main` | Kode stabil dan siap rilis / produksi | Hanya menerima merge `--no-ff` dari `develop` atau `hotfix/*` |
| `develop` | Integrasi utama seluruh fitur | Menerima merge `--no-ff` dari branch fitur/perbaikan/dokumen |
| `feat/<nama>` | Penambahan fitur baru | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `fix/<nama>` | Perbaikan bug non-darurat | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `perf/<nama>` | Optimasi performa | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `refactor/<nama>` | Perubahan struktur tanpa mengubah perilaku | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `test/<nama>` | Penambahan atau perbaikan pengujian & CI | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `docs/<nama>` | Pembaruan dokumentasi | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `chore/<nama>` | Konfigurasi build, tooling, atau housekeeping | Dibuat dari `develop`, di-merge `--no-ff` kembali ke `develop` |
| `hotfix/<nama>` | Perbaikan darurat di produksi | Dibuat dari `main`, di-merge `--no-ff` ke `main` **dan** `develop` |

* Selalu gunakan **`git merge --no-ff`** agar riwayat setiap branch tetap terlihat jelas pada grafik commit.
* Jangan menulis ulang riwayat branch bersama (`main`/`develop`) yang sudah di-push ke remote.

---

## 4. Standar Pesan Commit & Annotated Tag

* **Conventional Commits:** gunakan format `<type>(<scope>): <ringkasan singkat>`.
  * Tipe umum: `feat`, `fix`, `perf`, `refactor`, `test`, `docs`, `chore`, `build`, `ci`, `release`.
* **Judul + body deskriptif:** setiap commit wajib memiliki judul singkat (`-m "..."`) dan body deskriptif (`-m "..."`) yang merangkum:
  1. File atau modul apa yang ditambahkan/diubah.
  2. Detail teknis utama dan bugfix penting.
  3. Status verifikasi yang jujur (test mana yang lulus, serta bagian mana yang belum diuji/ditunda).
* **ASCII murni tanpa emoji:** seluruh pesan commit, deskripsi tag, catatan rilis, dan nama branch wajib menggunakan karakter ASCII murni tanpa emoji.
* **Annotated tag untuk milestone:** setiap versi rilis (misalnya `v1.0.0`, `v1.1.0`, `v2.0.0-rc.1`) wajib menggunakan annotated tag:

  ```bash
  git tag -a vX.Y.Z -m "Release vX.Y.Z: ringkasan singkat"
  ```
* **Semantic Versioning (SemVer):**
  * `MAJOR`: perubahan arsitektur besar atau breaking change.
  * `MINOR`: fitur baru yang kompatibel ke belakang.
  * `PATCH`: perbaikan bug, keamanan, atau pemeliharaan kecil.

---

## 5. Aturan `git push`, Remote & GitHub Actions

* **Remote default HTTPS:** gunakan URL HTTPS sebagai default untuk perintah `git remote` / `git push`, dan cantumkan alternatif SSH sebagai komentar.
* **Isolasi multi-akun:** jika mesin lokal dipakai untuk lebih dari satu akun GitHub, pastikan identitas `user.name`, `user.email`, serta konfigurasi SSH/direktori tetap terisolasi per proyek atau per akun.
* **Push eksplisit:** sebutkan nama branch secara eksplisit saat push (contoh: `git push origin feat/nama-fitur develop main`). Hindari `git push --force` pada `main` dan `develop`.
* **Izin workflow CI:** jika ada perubahan pada `.github/workflows/*.yml`, sertakan pengingat bahwa Personal Access Token (PAT) HTTPS wajib memiliki scope **`workflow`**.
* **Aturan trigger tag GitHub Actions:**
  * Untuk tag rilis yang memicu CI (`on: push: tags`), **dorong satu tag rilis itu saja** secara terpisah:

    ```bash
    git push origin vX.Y.Z
    ```
  * Jangan hanya mengandalkan `git push origin --tags` saat mengirim banyak tag sekaligus, karena GitHub Actions tidak memicu workflow jika lebih dari 3 tag dikirim dalam satu perintah push.

---

## 6. Template Perintah Standar (Bash WSL2)

```bash
# 0. Verifikasi awal (read-only)
git status --short -uall
git remote -v
git branch -a
git tag -l

# 1. Buat branch fitur dari develop
git checkout develop
git checkout -b feat/contoh-fitur

# 2. Stage path file eksplisit (dilarang git add -A atau git add .)
git add \
  path/ke/file_1 \
  path/ke/file_2

# 3. Commit dengan judul + body ASCII deskriptif
git commit \
  -m "feat(scope): ringkasan perubahan" \
  -m "Merangkum file yang diubah, detail teknis utama, serta status pengujian yang benar-benar sudah dijalankan."

# 4. Merge kembali ke develop dengan --no-ff
git checkout develop
git merge --no-ff feat/contoh-fitur -m "chore(merge): integrate feat/contoh-fitur into develop"

# 5. (Opsional saat rilis) Merge ke main dan buat annotated tag
git checkout main
git merge --no-ff develop -m "release: vX.Y.Z"
git tag -a vX.Y.Z -m "Release vX.Y.Z: ringkasan rilis"

# 6. Push eksplisit branch dan satu tag pemicu CI
git push origin feat/contoh-fitur develop main
git push origin vX.Y.Z

# 7. Verifikasi akhir
git status
git log --oneline --graph --decorate -n 20
```

---

## 7. Prompt Siap Salin untuk AI Agent (Audit Read-Only & Generate Command Git)

Salin seluruh blok di bawah ini dan sesuaikan bagian yang diberi tanda `<...>` sebelum dikirim ke AI agent:

```markdown
Tugas: lakukan **audit read-only** terhadap seluruh perubahan yang belum di-commit di `<PATH_REPO>`, lalu **buatkan rangkaian command Git yang lengkap dan siap copy-paste di Bash (Linux/WSL2)** dari posisi branch saat ini hingga push ke remote.

**Aturan Wajib:**
1. **Dilarang menjalankan perintah mutasi Git atau menghapus file** (`git checkout`, `git add`, `git commit`, `git tag`, `git merge`, `git push`, `rm`). Lakukan audit secara *read-only* saja, lalu tampilkan seluruh perintah di chat agar saya yang mengeksekusinya.
2. **Bash kompatibel:** seluruh perintah wajib valid untuk Bash Linux/WSL2 (bukan PowerShell).
3. **ASCII murni tanpa emoji** pada seluruh nama branch, pesan commit, deskripsi tag, dan catatan.
4. **Dilarang memakai `git add -A` atau `git add .`:** setiap `git add <path...>` wajib mencantumkan path file nyata hasil `git status --short -uall`. Jangan mengarang path yang tidak ada di disk.
5. **Remote target:** gunakan **HTTPS** (`<URL_HTTPS_REPO>`) sebagai default, dan cantumkan alternatif **SSH** (`<URL_SSH_REPO>`) dalam komentar.

**Tahap 1 — Audit Read-Only:**
Periksa dan laporkan secara singkat:
1. Branch aktif, commit terakhir `main` & `develop`, daftar tag (`git tag -l`), serta isi `git status --short -uall`.
2. Daftar file sementara, artefak build, binary lokal, atau file `.env` yang harus **diabaikan/tidak ikut ter-stage**.
3. Isi `.git/hooks/pre-commit` (jika ada) dan `.github/workflows/*.yml` (jika ada).
4. Cek apakah ada perubahan pada `.github/workflows/*.yml` (jika ada, beri pengingat PAT scope `workflow`).

**Tahap 2 — Susun Rangkaian Perintah Git:**
- Gunakan alur GitFlow (`develop` -> branch `<type>/<nama>` -> commit atomik -> `git merge --no-ff` ke `develop` -> bila rilis, `git merge --no-ff` ke `main` + `git tag -a <versi>`).
- Gunakan **Conventional Commits** dengan judul (`-m "..."`) dan body deskriptif (`-m "..."`) yang mencakup daftar modul/file, detail teknis utama, serta status pengujian yang jujur (apa yang lulus dan apa yang belum diuji).
- Push nama branch secara eksplisit (`git push origin <branch...> develop main`).
- Jika ada tag rilis yang memicu GitHub Actions, buatkan perintah **push satu tag secara terpisah** (`git push origin <tag>`) agar trigger `on: push: tags` tetap berjalan.

**Format Output:**
1. Ringkasan Audit Read-Only.
2. Tabel Peta `Branch -> File Nyata -> Tag Milestone`.
3. Blok Command Bash Step-by-Step Lengkap (termasuk verifikasi akhir `git status`, `git branch -a`, `git tag -l`, dan `git log --oneline --graph --decorate -n 20`).
4. Catatan singkat pasca-push (cek GitHub Actions, PAT scope `workflow` bila perlu, dan verifikasi artefak rilis).
```