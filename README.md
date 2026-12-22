# HMFoMT (Symbian S60v3 FP1/FP2 & Nokia E6)

Proyek aplikasi native C++ **HMFoMT** untuk perangkat Symbian S60v3 FP1, S60v3 FP2, dan Nokia E6.

* **Nama Aplikasi:** `HMFoMT`
* **Developer / Vendor:** `Marvelous Jr.`
* **UID3:** `0xE84F4D54`
* **Target Binary Internal:** `HMFoMT.exe`
* **Output Installer:** `HMFoMT.sis` & `HMFoMT.sisx`

## Struktur Proyek

* `group/` — `bld.inf` dan `HMFoMT.mmp` (konfigurasi target `GCCE`)
* `data/` — `HMFoMT.loc`, `HMFoMT.rss`, `HMFoMT_reg.rss` (`caption` / `short_caption` = `HMFoMT`)
* `gfx/` — `hmfomt_icon.bmp` (`96x96`, 24-bit RGB), `hmfomt_icon_mask.bmp` (`96x96`, 8-bit grayscale mask), dan `hmfomt_icon.png` (master squircle transparan `952x952`)
* `inc/` & `src/` — header (`HMFoMT.hrh`) dan kode sumber C++ native (`HMFoMTApp`, `HMFoMTDocument`, `HMFoMTAppUi`, `HMFoMTView`, `HMFoMTViewport`, `HMFoMTFramebuffer`, `HMFoMTAssetLoader`, `HMFoMTHud`, `HMFoMTStateManager`)
* `sis/` — `HMFoMT.pkg` (vendor `Marvelous Jr.`) dan `HMFoMT_S60v2_ref.pkg` (referensi Nokia N70 / S60v2 FP3)
* `tools/` — `convert_assets.py` (konverter tileset BGR555 ke `.hmts`)
* `.github/workflows/build-s60v3.yml` — workflow otomatis GitHub Actions menggunakan Wine & rilis SDK `sdks60v31` (`blueeyesx/N-PSX`), penandatanganan *self-signed* atas nama `Marvelous Jr.`

## Fitur Utama

* Mesin kamera **widescreen tanpa distorsi** (mode Asli 3:2, Widescreen 1:1, dan Layar Penuh 1:1).
* **HUD modular** yang dapat digeser via tombol arah / sentuh layar dan otomatis tersimpan terpisah untuk profil *Portrait* & *Landscape*, serta tersembunyi saat kotak dialog NPC aktif.
* **Save State / Load State** 3 slot biner dengan checksum integritas **FNV-1a** (`C:\Data\HMFoMT\slot1.sav`–`slot3.sav`).
* **Asset Loader `.hmts`** dengan fallback tileset & sprite prosedural bawaan sehingga tidak mengandung aset berhak cipta.

## Cara Menggunakan

1. **Build baru via GitHub Actions:** Unggah isi ZIP ini ke repositori GitHub Anda, lalu jalankan workflow **Build HMFoMT S60v3** untuk mengunduh artefak `HMFoMT.sis` & `HMFoMT.sisx`.
2. **Pembaruan pada repo lama:** Hapus file lama `HMFoMTNative.*` (`group/HMFoMTNative.mmp`, `inc/HMFoMTNative.hrh`, `data/HMFoMTNative.loc`, `data/HMFoMTNative.rss`, `data/HMFoMTNative_reg.rss`, `sis/HMFoMTNative_S60v3.pkg`) sebelum menyalin isi ZIP ini agar tidak ada target `HMFoMTNative` yang tersisa.

## Catatan Instalasi

* **Nokia E6 (S60v3 / Anna):** Jika sebelumnya sudah terpasang build `HMFoMTNative` (atau build `HMFoMT` lama tanpa ikon / sertifikat berbeda), hapus instalasi lama terlebih dahulu sebelum memasang `HMFoMT.sisx` agar tidak muncul *Update error* dan cache ikon diperbarui.
* **Nokia N70 (S60v2 FP3 / `ARMI`):** Gunakan `sis/HMFoMT_S60v2_ref.pkg` sebagai acuan header paket (S60v2 tidak memakai baris vendor `%{"..."}` / `:"..."`).
