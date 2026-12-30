# Standar Dokumentasi, Lisensi & Tata Kelola Repo (Universal)

Dokumen ini adalah pasangan dari `GIT_RULES.md` yang dapat disalin ke repositori proyek mana pun. Tujuannya adalah menyeragamkan struktur file `.md`, pemilihan `LICENSE`, konfigurasi lintas OS (Linux/WSL2 dan Windows), template kolaborasi GitHub, serta prompt audit untuk AI agent agar seluruh repositori memiliki standar dokumentasi yang jujur, rapi, dan siap rilis.

---

## 1. Peta Lengkap File `.md` & Standar Repositori

Gunakan peta ini sesuai skala proyek—repo kecil tidak wajib memiliki semua file, tetapi file inti harus tetap konsisten.

| Kategori | Path File | Fungsi Utama | Wajib / Opsional |
| :--- | :--- | :--- | :--- |
| **Inti Publik (Root)** | `README.md` | Logo/header, alasan dibuat, keunggulan, instalasi, contoh cepat, peta dokumen | Wajib (semua proyek) |
| **Inti Publik (Root)** | `LICENSE` | Izin hukum pemakaian, modifikasi, dan distribusi (tanpa ekstensi `.txt`/`.md`) | Wajib sebelum Public / rilis |
| **Inti Publik (Root)** | `CHANGELOG.md` | Riwayat perubahan faktual per versi (`SemVer`) | Wajib (proyek berversi) |
| **Kolaborasi & Keamanan** | `CONTRIBUTING.md` | Prasyarat toolchain, standar kode, alur branch/PR, matriks pengujian | Disarankan / tim & open-source |
| **Kolaborasi & Keamanan** | `SECURITY.md` | Batas resource/keamanan, *threat model*, cara melapor celah keamanan | Wajib untuk CLI/backend/runtime |
| **Kolaborasi & Keamanan** | `CODE_OF_CONDUCT.md` | Aturan perilaku kontributor dan mekanisme pelaporan | Opsional (saat buka kontribusi) |
| **Kolaborasi & Keamanan** | `THIRD_PARTY_NOTICES.md` | Atribusi kode, ikon, font, atau library pihak ketiga yang dibundel | Wajib bila ada aset pihak ketiga |
| **Blueprint Produk & Teknis** | `PRD.md` | Masalah, visi, persona, scope, *Non-Goals*, persyaratan fungsional/non-fungsional | Proyek menengah-besar |
| **Blueprint Produk & Teknis** | `ARCHITECTURE.md` | Diagram arsitektur (Mermaid), peta modul, kepemilikan memori, *trade-offs* | Proyek menengah-besar |
| **Blueprint Produk & Teknis** | `ROADMAP.md` | Tahapan versi, target milestone, status jujur (`[Done]`, `[In Progress]`, `[Planned]`) | Proyek iteratif |
| **Aturan Kerja AI Agent** | `GIT_RULES.md` | Aturan Git manual, staging eksplisit, GitFlow, push, dan tag CI | Wajib bila pakai AI agent |
| **Aturan Kerja AI Agent** | `DOCS_AND_REPO_RULES.md` | Dokumen ini (standar `.md`, `LICENSE`, config repo, template `.github/`) | Wajib bila pakai AI agent |
| **Dokumentasi Teknis (`docs/`)** | `docs/GETTING_STARTED.md` | Tutorial langkah demi langkah dari nol sampai jalan | Library, CLI, API, bahasa |
| **Dokumentasi Teknis (`docs/`)** | `docs/CLI_REFERENCE.md` / `docs/API.md` | Referensi seluruh command, flag, endpoint, dan exit codes | CLI, backend, SDK |
| **Dokumentasi Teknis (`docs/`)** | `docs/LANGUAGE_SPEC.md` / `docs/SPEC.md` | Spesifikasi formal (EBNF, protokol, format biner, skema data) | Bahasa, runtime, protokol |
| **Catatan Kerja Privat** | `TODO.md`, `MEMORY.md`, `SCRATCHPAD.md` | Catatan eksperimen/kerja lokal (masukkan ke `.gitignore` bila repo Public) | Lokal saja |
| **Konfigurasi Repo** | `.gitignore` | Blok file build, binary, cache, `.env`, dan file sementara | Wajib (semua proyek) |
| **Konfigurasi Repo** | `.gitattributes` | Kunci line ending (`LF`/`CRLF`) dan tandai file biner | Wajib (WSL2 / lintas OS) |
| **Konfigurasi Repo** | `.editorconfig` | Seragamkan indentasi, charset `utf-8`, dan *trailing newline* | Wajib (semua proyek) |
| **Template GitHub (`.github/`)** | `PULL_REQUEST_TEMPLATE.md` | Checklist kualitas dan verifikasi untuk setiap PR | Proyek tim / open-source |
| **Template GitHub (`.github/`)** | `ISSUE_TEMPLATE/bug_report.md` | Form laporan bug terstruktur | Proyek publik |
| **Template GitHub (`.github/`)** | `ISSUE_TEMPLATE/feature_request.md` | Form usulan fitur terstruktur | Proyek publik |

> Catatan GitHub: `SECURITY.md` dan `CONTRIBUTING.md` cukup diletakkan di **satu** tempat (root atau `docs/`), jangan diduplikasi agar tidak saling tidak sinkron.

---

## 2. Standar Kualitas Penulisan & Anti-Slop

Seluruh file `.md` wajib mengikuti standar berikut:

1. **Audit faktual sebelum menulis:** periksa kode sumber, config build, dan test aktual sebelum menulis nama file, flag CLI, fungsi, batas resource, atau hasil pengujian. **Dilarang mengarang fitur atau angka benchmark.**
2. **Bahasa lugas (*anti-slop*):** gunakan bahasa teknis yang jelas, padat, dan natural (istilah teknis seperti *lexer, AST, bytecode VM, non-blocking, zero-dependency* boleh tetap dalam bahasa Inggris). Hindari kata klise promosi (*"revolusioner"*, *"game-changer"*, *"next-generation"*, *"seamlessly"*, dll.).
3. **ASCII murni tanpa emoji:** gunakan penanda tekstual seperti `[OK]`, `[ERR]`, `[WARN]`, `[Done]`, `[In Progress]`, `[Planned]`, `[Deferred]`.
4. **Diagram Mermaid valid:** bungkus dengan ```` ```mermaid ```` dan hindari karakter khusus di dalam label node tanpa tanda kutip.
5. **Tautan relatif valid:** setiap link internal antar `.md` dan aset gambar (misalnya logo SVG/PNG) wajib diuji keberadaannya di disk.
6. **Status jujur:** pisahkan tegas antara fitur yang sudah diuji, yang masih `[Partial]`/`[In Progress]`, dan yang baru `[Planned]`.

---

## 3. Panduan Memilih `LICENSE` & Atribusi Pihak Ketiga

*(Panduan praktis rekayasa perangkat lunak, bukan nasihat hukum formal.)*

| Opsi Lisensi | Karakteristik Utama | Cocok Untuk |
| :--- | :--- | :--- |
| **MIT License** | Permisif, ringkas; bebas dipakai, diubah, dan didistribusikan ulang selama copyright & teks lisensi asli tetap disertakan | Bahasa pemrograman, CLI, library, ekstensi editor |
| **Apache-2.0** | Permisif dengan klausa lisensi paten eksplisit dan kewajiban mencatat perubahan pada file yang dimodifikasi | Framework, tool tim/perusahaan, ekosistem besar |
| **GPL-3.0** | *Copyleft*; turunan yang didistribusikan wajib tetap open-source GPL-3.0 | Aplikasi/tools yang tidak ingin ditutup ulang menjadi proprietary |
| **All Rights Reserved** | Bukan open-source; publik tidak otomatis mendapat izin menyalin atau memakai | Repo **Private**, produk komersial, atau proyek klien |

### Aturan File `LICENSE`

* Gunakan nama file **`LICENSE`** polos (tanpa `.txt` atau `.md`) di root repo agar terdeteksi otomatis oleh GitHub.
* Jangan mengedit klausa hukum standar; cukup sesuaikan **tahun** dan **nama pemegang hak cipta**.
* Untuk **monorepo / sub-paket** yang dipaketkan terpisah (mis. ekstensi VS Code `.vsix`, ekstensi Zed, atau package terpisah), salin `LICENSE` ke dalam sub-folder paket tersebut.
* Jika proyek menyertakan ikon, font, kode cuplikan, atau library pihak ketiga berlisensi berbeda, buat file **`THIRD_PARTY_NOTICES.md`**.

### Template MIT License (`LICENSE`)

```text
MIT License

Copyright (c) <TAHUN> <NAMA_PEMILIK_ATAU_ORGANISASI>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## 4. Template Konfigurasi Repo Lintas OS (WSL2 / Linux / Windows)

### Template `.gitattributes`

```gitattributes
* text=auto eol=lf

# Dokumentasi & konfigurasi
*.md text eol=lf
*.txt text eol=lf
*.json text eol=lf
*.toml text eol=lf
*.yml text eol=lf
*.yaml text eol=lf
*.svg text eol=lf

# Script Linux / source code
*.sh text eol=lf
*.c text eol=lf
*.h text eol=lf
*.py text eol=lf
*.js text eol=lf
*.ts text eol=lf
*.html text eol=lf
*.css text eol=lf
*.zvk text eol=lf

# Khusus Windows
*.iss text eol=crlf
*.ps1 text eol=crlf
*.bat text eol=crlf
*.cmd text eol=crlf

# File biner
*.png binary
*.jpg binary
*.jpeg binary
*.webp binary
*.ico binary
*.exe binary
*.dll binary
*.so binary
*.zbc binary
*.zip binary
*.tar.gz binary
```

### Template `.editorconfig`

```ini
root = true

[*]
charset = utf-8
end_of_line = lf
insert_final_newline = true
trim_trailing_whitespace = true
indent_style = space
indent_size = 2

[*.{c,h,py}]
indent_size = 4

[Makefile]
indent_style = tab

[*.{iss,ps1,bat,cmd}]
end_of_line = crlf

[*.md]
trim_trailing_whitespace = false
```

### Checklist `.gitignore` Minimum

* Direktori build/output: `build/`, `dist/`, `out/`, `target/`, `node_modules/`
* Environment & rahasia: `.env`, `.env.local`, `*.pem`, `*.key`
* File editor & OS: `.DS_Store`, `Thumbs.db`, `*.swp`, `*.swo`
* Scratch lokal: `*.log`, `*.tmp`, `output.txt`, `SCRATCHPAD.md`

---

## 5. Template GitHub (`.github/`)

### `.github/PULL_REQUEST_TEMPLATE.md`

```markdown
## Ringkasan Perubahan
- ...

## Jenis Perubahan
- [ ] Fitur baru (`feat`)
- [ ] Perbaikan bug (`fix`)
- [ ] Optimasi / refactor (`perf` / `refactor`)
- [ ] Dokumentasi (`docs`)
- [ ] Build / CI / konfigurasi repo (`chore` / `ci`)

## Verifikasi yang Sudah Dijalankan
- [ ] Build bersih tanpa warning/error
- [ ] Suite pengujian relevan lulus (lampirkan perintah singkat)
- [ ] Dokumentasi (`.md`) dan `CHANGELOG.md` sudah disinkronkan bila perlu
- [ ] Tidak ada file sementara, binary lokal, atau kredensial yang ikut ter-commit

## Catatan Risiko / Hal yang Belum Diuji
- ...
```

### `.github/ISSUE_TEMPLATE/bug_report.md`

````markdown
---
name: Bug Report
about: Laporkan perilaku tidak sesuai atau error pada proyek
title: "fix: "
labels: bug
---

## Deskripsi Masalah
Jelaskan secara singkat apa yang terjadi dan apa yang seharusnya terjadi.

## Langkah Reproduksi
1. ...
2. ...

## Lingkungan
- OS / Versi (mis. WSL2 Debian 13, Windows 11):
- Versi proyek:

## Output Error / Log (ASCII)
```text
Tempel output error di sini
````

````

### `.github/ISSUE_TEMPLATE/feature_request.md`

```markdown
---
name: Feature Request
about: Usulkan fitur baru atau peningkatan teknis
title: "feat: "
labels: enhancement
---

## Masalah atau Kebutuhan
Jelaskan kebutuhan konkret yang ingin diselesaikan.

## Usulan Solusi
Deskripsikan pendekatan atau perilaku yang diharapkan.

## Alternatif / Batasan
Catatan batasan teknis, kompatibilitas, atau opsi lain yang dipertimbangkan.
````

---

## 6. Aturan Git & Push Khusus File `.md`, `LICENSE` & Tata Kelola Repo

Selaras dengan `GIT_RULES.md`:

* **Pemisahan branch:**
  * Perubahan dokumentasi `.md`: gunakan branch `docs/<nama>` (contoh: `docs/complete-v3-docs`).
  * Penambahan `LICENSE`, `.gitattributes`, `.editorconfig`, `.gitignore`, dan `.github/`: gunakan branch `chore/<nama>` (contoh: `chore/repo-governance`).
* **Conventional Commits (ASCII murni, tanpa emoji):**
  * `docs: update README, CHANGELOG, and technical guides`
  * `chore(legal): add MIT LICENSE`
  * `chore(repo): add .gitattributes, .editorconfig, and GitHub templates`
* **Staging eksplisit:** sebutkan setiap path file satu per satu di `git add`. Dilarang memakai `git add -A` atau `git add .`.
* **Tidak perlu tag rilis baru:** commit yang hanya mengubah `.md`, `LICENSE`, atau template `.github/` cukup di-merge `--no-ff` ke `develop` lalu `main` dan di-push — **jangan** membuat tag `vX.Y.Z` baru agar workflow rilis CI tidak membangun ulang artefak tanpa perubahan kode.

---

## 7. Prompt Siap Salin untuk AI Agent (Audit & Lengkapi Semua `.md`, `LICENSE` & Config Repo)

Salin blok prompt di bawah ini, ganti semua placeholder `<...>`, lalu jalankan di AI agent:

```markdown
Tugas: lakukan **audit faktual** terhadap codebase di `<PATH_REPO>`, lalu **perbarui seluruh file `.md` yang sudah ada**, **tambahkan file `.md` pelengkap yang kurang**, serta **siapkan `LICENSE`, `.gitattributes`, `.editorconfig`, dan template `.github/`** agar repositori siap rilis dan terstandar penuh.

### Aturan Wajib
1. **Audit kode aktual terlebih dahulu:** periksa source code, build config, test, examples, assets, dan CI workflow. Dilarang mengarang fitur, nama file, perintah CLI, atau angka benchmark yang tidak ada di disk.
2. **Gaya penulisan anti-slop:** gunakan **Bahasa Indonesia teknis yang lugas dan natural** (istilah teknis seperti *lexer, parser, API, bytecode VM, non-blocking* tetap dalam bahasa Inggris). Dilarang memakai kalimat promosi klise dan dilarang memakai emoji (gunakan penanda ASCII `[OK]`, `[ERR]`, `[WARN]`, `[Done]`, `[In Progress]`, `[Planned]`).
3. **Diagram Mermaid valid:** sertakan diagram Mermaid pada dokumen relevan dan pastikan sintaksnya valid di GitHub Markdown.
4. **Kontrol Git tetap manual:** buat/edit file langsung di working tree, tetapi **DILARANG menjalankan `git checkout`, `git add`, `git commit`, `git tag`, `git merge`, `git push`, atau menghapus file**.

### Checklist File yang Harus Diaudit / Dibuat
1. **File `.md` Inti:**
   - `README.md`: logo (jika ada di `<PATH_LOGO>`), badge relevan, alasan proyek dibuat, keunggulan konkret + tabel, diagram arsitektur Mermaid, instalasi lengkap, contoh kode nyata, tabel referensi cepat, dan peta dokumentasi.
   - `CHANGELOG.md`: sinkron dengan versi dan perubahan aktual.
   - `ROADMAP.md`: status milestone jujur dan konsisten antara tabel master dan detail.
   - `PRD.md`, `ARCHITECTURE.md` (diagram Mermaid + peta modul aktual), `CONTRIBUTING.md`.
   - `docs/LANGUAGE_SPEC.md` atau `docs/API.md`, `docs/SECURITY.md` (batas resource & mitigasi nyata), `docs/GETTING_STARTED.md`, `docs/CLI_REFERENCE.md`.
2. **Lisensi & Atribusi:**
   - `LICENSE` (pilih: `<MIT / Apache-2.0 / GPL-3.0 / All Rights Reserved>`, tahun `<TAHUN>`, pemegang hak cipta `<NAMA_PEMILIK>`).
   - Salin `LICENSE` ke sub-paket yang dipaketkan terpisah (bila ada).
   - `THIRD_PARTY_NOTICES.md` (bila ada aset/library pihak ketiga).
3. **Konfigurasi Repo & Template GitHub:**
   - `.gitattributes` (kunci `LF` untuk source/`.md`/`.sh`, `CRLF` untuk file Windows, `binary` untuk aset biner).
   - `.editorconfig` (UTF-8, indentasi konsisten).
   - `.github/PULL_REQUEST_TEMPLATE.md` serta `.github/ISSUE_TEMPLATE/{bug_report.md,feature_request.md}`.

### Verifikasi Wajib Sebelum Selesai
1. Cek seluruh tautan relatif antar file `.md` dan path gambar (0 link mati).
2. Pastikan seluruh blok Mermaid tertutup rapi dan valid.
3. Pastikan 0 karakter emoji/non-ASCII yang tidak diinginkan pada dokumen dan template.
4. Pastikan tidak ada file sementara/scratch tertinggal di repo.

### Format Output Akhir
1. Ringkasan tabel file yang diperbarui dan dibuat baru.
2. Daftar temuan audit faktual penting (ketidaksinkronan lama yang dikoreksi).
3. Perintah Git **Bash (Linux/WSL2)** lengkap siap salin dengan **staging path eksplisit** (tanpa `git add -A`/`git add .`), branch terpisah (`docs/...` dan `chore/...`), Conventional Commits judul + body ASCII, merge `--no-ff` ke `develop` dan `main`, serta push HTTPS (`<URL_HTTPS_REPO>`) dengan alternatif SSH di komentar — **tanpa membuat tag rilis baru**.
```