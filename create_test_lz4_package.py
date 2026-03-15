#!/usr/bin/env python3
"""
Quick test: Create sample LZ4 compressed files with manifest
"""
import os
import sys
import lz4.frame

# Create test data
os.makedirs("test_compression", exist_ok=True)

# Create test files
test_files = [
    ("test_compression/file1.txt", "This is file 1 with some content\n" * 1000),
    ("test_compression/file2.txt", "This is file 2 with different content\n" * 500),
]

# Compress each file
manifest_lines = []

for src_path, content in test_files:
    # Write original file
    with open(src_path, "w") as f:
        f.write(content)
    
    original_size = len(content)
    
    # Compress
    compressed_data = lz4.frame.compress(content.encode())
    compressed_size = len(compressed_data)
    
    # Write compressed file with .lz4 extension
    compressed_path = src_path + ".lz4"
    with open(compressed_path, "wb") as f:
        f.write(compressed_data)
    
    # Add to manifest (format: src_rel|dst_rel|original_size|compressed_size)
    filename = os.path.basename(src_path)
    manifest_lines.append(f"{filename}.lz4|{filename}|{original_size}|{compressed_size}")
    
    print(f"✓ {filename}")
    print(f"  Original:   {original_size:,} bytes")
    print(f"  Compressed: {compressed_size:,} bytes")
    print(f"  Ratio:      {compressed_size/original_size*100:.1f}%")

# Write manifest
manifest_path = "test_compression/manifest.txt"
with open(manifest_path, "w") as f:
    f.write("# LZ4 Decompression Manifest v1\n")
    f.write("# Fields: src_rel|dst_rel|original_size|compressed_size\n")
    for line in manifest_lines:
        f.write(line + "\n")

print(f"\n✓ Manifest created: {manifest_path}")
print(f"\nTo use on PS5:")
print(f"  1. Transfer 'test_compression' folder to /mnt/usb0/")
print(f"  2. Run: LZ4DecompressionPS5.elf /mnt/usb0/test_compression/manifest.txt /mnt/usb0/test_compression /data/restored")
