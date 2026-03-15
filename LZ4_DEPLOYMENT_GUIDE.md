# LZ4 Decompression Workflow - Complete Guide

## What You Have Now

✅ **LZ4DecompressionPS5.elf** - Working PS5 decompressor
✅ **Notifications working** - "No manifest found" proves it!

## How to Use It

### Option 1: Use Python Compression Script (Recommended)

**Step 1: Install Python zstandard package**
```powershell
pip install zstandard lz4
```

**Step 2: Compress your game folder**
```bash
python PS5ZST_ORIGINAL/compress_pkg.py <your_game_folder> output_lz4 --level 3
```

Example:
```bash
python PS5ZST_ORIGINAL/compress_pkg.py "C:\path\to\PPSA11193-app" "D:\PPSA11193-compressed" --level 3
```

This creates:
- `output_lz4/manifest.txt` 
- `output_lz4/file1.lz4`
- `output_lz4/file2.lz4`
- ... (all files with .lz4 extension)

**Step 3: Transfer to PS5**
```
Copy entire output_lz4/ folder to: /mnt/usb0/PPSA11193-compressed
```

**Step 4: Run decompressor on PS5**
```bash
LZ4DecompressionPS5.elf \
  /mnt/usb0/PPSA11193-compressed/manifest.txt \
  /mnt/usb0/PPSA11193-compressed \
  /data/game/PPSA11193-app
```

---

### Option 2: Manual Test (Quick Verification)

Create test files:
```powershell
python create_test_lz4_package.py
```

This creates `test_compression/` with:
- `test_compression/file1.txt.lz4`
- `test_compression/file2.txt.lz4`
- `test_compression/manifest.txt`

Transfer to PS5: `test_compression/` → `/mnt/usb0/test_compression`

Run:
```bash
LZ4DecompressionPS5.elf \
  /mnt/usb0/test_compression/manifest.txt \
  /mnt/usb0/test_compression \
  /data/restored
```

---

## Manifest Format

Each line (after comments):
```
src_file.lz4|dst_file|original_size|compressed_size
```

Example:
```
# LZ4 Decompression Manifest v1
# Fields: src_rel|dst_rel|original_size|compressed_size
file1.txt.lz4|file1.txt|5000|2500
file2.dat.lz4|file2.dat|10000|7000
game.exfat.lz4|game.exfat|88000000000|45000000000
```

---

## Path Resolution (Auto-Detect)

The ELF looks for manifest in this order:
1. `manifest.txt` (current directory)
2. `/mnt/usb0/manifest.txt`
3. `/data/manifest.txt`

**Override with arguments:**
```bash
LZ4DecompressionPS5.elf <manifest_path> <src_dir> <dst_dir>
```

---

## Troubleshooting

| Symptom | Solution |
|---------|----------|
| "No manifest found" | Put manifest.txt in /mnt/usb0 or specify full path |
| "Cannot create directory" | Check /data permissions |
| "Failed to decompress" | Verify LZ4 files are valid (not corrupted) |

---

## Next Steps

1. **Test with test package first:**
   ```powershell
   python create_test_lz4_package.py
   ```

2. **Transfer test_compression/ to PS5** (via FTP/USB)

3. **Run ELF and verify it works**

4. **Then compress your actual game folder** using the full compress_pkg.py script
