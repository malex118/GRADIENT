# Duo Color Halftone (FFGL untuk Resolume)

Satu plugin source: 2 warna + halftone.

Parameter:
- Red/Green/Blue/Alpha 1 sampai 4: empat slot warna
- Jumlah Warna: 2, 3, atau 4 warna yang dipakai
- Mode: Split Kiri-Kanan, Split Atas-Bawah, Gradient Kiri-Kanan, Gradient Atas-Bawah
- Position: posisi garis split / titik tengah gradient (hanya untuk 2 warna; 3-4 warna dibagi rata)
- Geser: menggeser pola warna (berputar untuk split, bolak-balik untuk gradient); 0 = awal, 1 = satu siklus penuh, jadi bisa dianimasikan loop
- Softness: kelembutan tepi split (diabaikan di mode gradient)
- Halftone: 0 = off, 1 = penuh
- Dot Size, Dot Angle: ukuran dan sudut titik halftone

Cara build: push ke GitHub, buka tab Actions, tunggu selesai, unduh artifact `DuoColorHalftone-x64` (DuoColor.dll).
Pasang: taruh DLL di Documents\Resolume Avenue (atau Arena)\Extra Effects, restart Resolume.
